#include <gtest/gtest.h>
#include <protolatch/envelope_codec.hpp>

#include <stdexcept>

#include "application_messages/example_project/application_message.pb.h"
#include "example_project/diagnostics/health/status.pb.h"
#include "example_project/telemetry/sensors/reading.pb.h"

namespace {

using ApplicationMessage = application_messages::example_project::ApplicationMessage;
using WireReading = example_project::telemetry::sensors::wire::Reading;
using WireStatus = example_project::diagnostics::health::wire::Status;

struct TestReading {
    int value;
};

struct MismatchedReading {};

} // namespace

template <>
class Codec<TestReading, WireReading> {
public:
    static WireReading process(const TestReading& reading) {
        WireReading message;
        message.set_value(reading.value + 1);
        return message;
    }
};

template <>
class Codec<WireReading, TestReading> {
public:
    static TestReading process(const WireReading& message) {
        return TestReading{message.value() - 1};
    }
};

template <>
class Codec<MismatchedReading, WireReading> {
public:
    static WireReading process(const MismatchedReading&) { return {}; }
};

template <>
struct protolatch::EnvelopeBinding<TestReading, ApplicationMessage>
    : protolatch::EnvelopeField<WireReading, ApplicationMessage::kReadingFieldNumber> {};

template <>
struct protolatch::EnvelopeBinding<TestReading, WireStatus>
    : protolatch::EnvelopeField<WireReading, WireStatus::kHealthyFieldNumber> {};

template <>
struct protolatch::EnvelopeBinding<MismatchedReading, ApplicationMessage>
    : protolatch::EnvelopeField<WireReading, ApplicationMessage::kStatusFieldNumber> {};

namespace {

TEST(EnvelopeCodec, ConvertsBothDirectionsUsingPayloadCodecs) {
    const auto envelope = protolatch::convert<TestReading, ApplicationMessage>(TestReading{17});

    ASSERT_EQ(envelope.payload_case(), ApplicationMessage::kReading);
    EXPECT_EQ(envelope.reading().value(), 18);
    const auto reading = protolatch::convert<ApplicationMessage, TestReading>(envelope);
    EXPECT_EQ(reading.value, 17);
}

TEST(EnvelopeCodec, SelectsOneofFieldForDefaultValuedPayload) {
    const auto envelope = protolatch::convert<TestReading, ApplicationMessage>(TestReading{-1});

    ASSERT_EQ(envelope.payload_case(), ApplicationMessage::kReading);
    EXPECT_EQ(envelope.reading().value(), 0);
    EXPECT_EQ(envelope.reading().sensor_id(), 0u);
}

TEST(EnvelopeCodec, RejectsUnsetOrDifferentPayload) {
    ApplicationMessage envelope;
    EXPECT_THROW((protolatch::convert<ApplicationMessage, TestReading>(envelope)),
                 std::invalid_argument);

    envelope.mutable_status()->set_healthy(true);
    EXPECT_THROW((protolatch::convert<ApplicationMessage, TestReading>(envelope)),
                 std::invalid_argument);
}

TEST(EnvelopeCodec, RejectsFieldOutsideOneof) {
    EXPECT_THROW((protolatch::convert<TestReading, WireStatus>(TestReading{17})),
                 std::invalid_argument);
}

TEST(EnvelopeCodec, RejectsOneofFieldWithMismatchedMessageType) {
    EXPECT_THROW((protolatch::convert<MismatchedReading, ApplicationMessage>(MismatchedReading{})),
                 std::invalid_argument);
}

} // namespace
