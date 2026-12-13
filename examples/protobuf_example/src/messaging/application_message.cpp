#include <example_project/messaging/application_message.hpp>
#include <protolatch_example/reading.hpp>

#include <protolatch/envelope_codec.hpp>

#include <stdexcept>
#include <type_traits>

#include "application_messages/example_project/application_message.pb.h"
#include "example_project/diagnostics/health/status.pb.h"
#include "example_project/telemetry/sensors/reading.pb.h"

namespace {

using example_project::diagnostics::health::Status;
using example_project::messaging::Payload;
using example_project::telemetry::sensors::Reading;
using protolatch::convert;
using WireApplicationMessage = application_messages::example_project::ApplicationMessage;
using WireReading = example_project::telemetry::sensors::wire::Reading;
using WireStatus = example_project::diagnostics::health::wire::Status;

} // namespace

template <>
class Codec<Reading, WireReading> {
public:
    static WireReading process(const Reading& reading) {
        WireReading message;
        message.set_sensor_id(reading.sensorId);
        message.set_value(reading.value);
        return message;
    }
};

template <>
class Codec<WireReading, Reading> {
public:
    static Reading process(const WireReading& message) {
        return Reading{message.sensor_id(), message.value()};
    }
};

template <>
class Codec<Status, WireStatus> {
public:
    static WireStatus process(const Status& status) {
        WireStatus message;
        message.set_healthy(status.healthy);
        return message;
    }
};

template <>
class Codec<WireStatus, Status> {
public:
    static Status process(const WireStatus& message) {
        return Status{message.healthy()};
    }
};

template <>
struct protolatch::EnvelopeBinding<Reading, WireApplicationMessage>
    : protolatch::EnvelopeField<WireReading, WireApplicationMessage::kReadingFieldNumber> {};

template <>
struct protolatch::EnvelopeBinding<Status, WireApplicationMessage>
    : protolatch::EnvelopeField<WireStatus, WireApplicationMessage::kStatusFieldNumber> {};

namespace {

template <typename Message>
std::string serializeMessage(const Message& message) {
    std::string bytes;
    if (!message.IsInitialized() || !message.SerializeToString(&bytes)) {
        throw std::runtime_error("Protobuf serialization failed");
    }
    return bytes;
}

template <typename Message>
Message parseMessage(const std::string& bytes) {
    Message message;
    if (!message.ParseFromString(bytes)) {
        throw std::runtime_error("Protobuf parsing failed");
    }
    return message;
}

} // namespace

template <>
class Codec<Payload, WireApplicationMessage> {
public:
    static WireApplicationMessage process(const Payload& payload) {
        return std::visit([](const auto& value) {
            using PayloadType = std::decay_t<decltype(value)>;
            return convert<PayloadType, WireApplicationMessage>(value);
        }, payload);
    }
};

template <>
class Codec<WireApplicationMessage, Payload> {
public:
    static Payload process(const WireApplicationMessage& message) {
        switch (message.payload_case()) {
        case WireApplicationMessage::kReading:
            return convert<WireApplicationMessage, Reading>(message);
        case WireApplicationMessage::kStatus:
            return convert<WireApplicationMessage, Status>(message);
        case WireApplicationMessage::PAYLOAD_NOT_SET:
            break;
        }
        throw std::runtime_error("Application message has no supported payload");
    }
};

namespace example_project::messaging {

std::string encode(const Payload& message) {
    return serializeMessage(convert<Payload, WireApplicationMessage>(message));
}

Payload decode(const std::string& bytes) {
    return convert<WireApplicationMessage, Payload>(parseMessage<WireApplicationMessage>(bytes));
}

} // namespace example_project::messaging

namespace protolatch_example {

std::string encode(const Reading& reading) {
    return serializeMessage(convert<Reading, WireReading>(reading));
}

Reading decode(const std::string& bytes) {
    return convert<WireReading, Reading>(parseMessage<WireReading>(bytes));
}

} // namespace protolatch_example
