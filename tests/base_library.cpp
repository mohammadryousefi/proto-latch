#include <protobuf_templates/codec.hpp>
#include <protobuf_templates/comms.hpp>
#include <protobuf_templates/serialization.hpp>
#include <send.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

struct Message {
    std::string payload;
    bool initialized = true;
    bool serializable = true;

    bool IsInitialized() const { return initialized; }

    bool SerializeToString(std::string* bytes) const {
        if (!serializable) {
            return false;
        }
        *bytes = 'M' + payload;
        return true;
    }

    bool ParseFromString(const std::string& bytes) {
        if (bytes.empty() || bytes.front() != 'M') {
            return false;
        }
        payload = bytes.substr(1);
        return true;
    }
};

struct Comms {
    int from = 0;
    int to = 0;
    std::string payload;

    void set_id_from(int id) { from = id; }
    void set_id_to(int id) { to = id; }
    void set_innerpayload(std::string bytes) { payload = std::move(bytes); }
    const std::string& innerpayload() const { return payload; }
};

struct DomainValue {
    std::string text;
};

} // namespace

template <>
class Codec<DomainValue, Message> {
public:
    static Message process(const DomainValue& value) { return Message{value.text}; }
};

template <>
class Codec<Message, DomainValue> {
public:
    static DomainValue process(const Message& message) { return DomainValue{message.payload}; }
};

namespace {

using protobuf_templates::convert;
using protobuf_templates::deserialize;
using protobuf_templates::makeComms;
using protobuf_templates::makeCommsCallback;
using protobuf_templates::serialize;
using protobuf_templates::unpackEnvelope;

enum class InputKind { MutableLvalue, ConstLvalue, Rvalue };

struct ConvertedValue {
    explicit ConvertedValue(int&) : kind(InputKind::MutableLvalue) {}
    explicit ConvertedValue(const int&) : kind(InputKind::ConstLvalue) {}
    explicit ConvertedValue(int&&) : kind(InputKind::Rvalue) {}

    InputKind kind;
};

TEST(CodecTest, PreservesInputValueCategories) {
    int mutableValue = 1;
    const int constValue = 2;
    EXPECT_EQ((convert<int, ConvertedValue>(mutableValue).kind), InputKind::MutableLvalue);
    EXPECT_EQ((convert<int, ConvertedValue>(constValue).kind), InputKind::ConstLvalue);
    EXPECT_EQ((convert<int, ConvertedValue>(3).kind), InputKind::Rvalue);
}

TEST(CodecTest, BorrowsSharedPointeeAsConst) {
    EXPECT_EQ((convert<int, ConvertedValue>(std::make_shared<int>(4)).kind), InputKind::ConstLvalue);
}

TEST(CodecTest, RejectsNullSharedPointer) {
    EXPECT_THROW((convert<int, ConvertedValue>(std::shared_ptr<int>{})), std::invalid_argument);
}

TEST(SerializationTest, PreservesEmbeddedNullBytes) {
    const std::string payload("a\0b", 3);
    const auto message = std::make_shared<Message>(Message{payload});
    const auto bytes = serialize(message);
    EXPECT_EQ(bytes, std::string("Ma\0b", 4));
    EXPECT_EQ(deserialize<Message>(bytes).payload, payload);
}

TEST(SerializationTest, RejectsUninitializedMessage) {
    Message message{"payload"};
    message.initialized = false;
    EXPECT_THROW(serialize(message), std::runtime_error);
}

TEST(SerializationTest, ReportsSerializationFailure) {
    Message message{"payload"};
    message.serializable = false;
    EXPECT_THROW(serialize(message), std::runtime_error);
}

TEST(SerializationTest, ReportsParseFailure) {
    EXPECT_THROW(deserialize<Message>("invalid"), std::runtime_error);
}

TEST(CommsTest, PreservesRoutingIdsAndEnvelope) {
    const Message envelope{"status"};
    const auto comms = makeComms<Comms>(7, 12, envelope);
    EXPECT_EQ(comms.from, 7);
    EXPECT_EQ(comms.to, 12);
    EXPECT_EQ(comms.innerpayload(), "Mstatus");
    EXPECT_EQ(unpackEnvelope<Message>(comms).payload, envelope.payload);
}

TEST(CommsTest, DispatchesOuterMessageAndDecodedEnvelope) {
    const Message envelope{"status"};
    const auto comms = std::make_shared<Comms>(makeComms<Comms>(7, 12, envelope));
    int calls = 0;
    auto dispatch = makeCommsCallback<Message>([&](const Comms& incoming, Message decoded) {
        ++calls;
        EXPECT_EQ(&incoming, comms.get());
        EXPECT_EQ(decoded.payload, envelope.payload);
    });
    dispatch(comms);
    EXPECT_EQ(calls, 1);
}

TEST(CommsTest, SkipsHandlerWhenEnvelopeIsMalformed) {
    const auto comms = std::make_shared<Comms>(Comms{7, 12, "invalid"});
    bool called = false;
    auto dispatch = makeCommsCallback<Message>([&](const Comms&, Message) {
        called = true;
    });
    EXPECT_THROW(dispatch(comms), std::runtime_error);
    EXPECT_FALSE(called);
}

TEST(SendTest, SendsSerializedValueAndReturnsTransportStatus) {
    const DomainValue value{"ready"};
    int calls = 0;
    const auto status = send<DomainValue, Message>(value, [&](const std::string& bytes) {
        ++calls;
        EXPECT_EQ(bytes, "Mready");
        return std::uint32_t{23};
    });
    EXPECT_EQ(calls, 1);
    EXPECT_EQ(status, 23u);
}

TEST(SendTest, CallbackUsesReverseCodecForSharedMessage) {
    const auto incoming = std::make_shared<const Message>(Message{"accepted"});
    EXPECT_EQ((callback<Message, DomainValue>(incoming).text), "accepted");
}

} // namespace
