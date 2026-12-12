#include <example_project/messaging/application_message.hpp>
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <variant>

#include "application_messages/example_project/application_message.pb.h"

namespace {

using example_project::diagnostics::health::Status;
using example_project::messaging::decode;
using example_project::messaging::encode;
using example_project::telemetry::sensors::Reading;
using WireMessage = application_messages::example_project::ApplicationMessage;

TEST(ApplicationMessage, EncodesReadingAsTheReadingPayload) {
    const Reading reading{731, -28};
    WireMessage message;
    ASSERT_TRUE(message.ParseFromString(encode(reading)));

    ASSERT_EQ(message.payload_case(), WireMessage::kReading);
    EXPECT_EQ(message.reading().sensor_id(), reading.sensorId);
    EXPECT_EQ(message.reading().value(), reading.value);
}

TEST(ApplicationMessage, EncodesDefaultStatusAsAnExplicitPayload) {
    const Status status{false};
    WireMessage message;
    ASSERT_TRUE(message.ParseFromString(encode(status)));

    ASSERT_EQ(message.payload_case(), WireMessage::kStatus);
    EXPECT_EQ(message.status().healthy(), status.healthy);
}

TEST(ApplicationMessage, DecodesReadingFromGeneratedEnvelope) {
    WireMessage message;
    message.mutable_reading()->set_sensor_id(927);
    message.mutable_reading()->set_value(-180);
    std::string bytes;
    ASSERT_TRUE(message.SerializeToString(&bytes));

    const auto payload = decode(bytes);
    const auto* reading = std::get_if<Reading>(&payload);
    ASSERT_NE(reading, nullptr);
    EXPECT_EQ(reading->sensorId, 927u);
    EXPECT_EQ(reading->value, -180);
}

TEST(ApplicationMessage, DecodesStatusFromGeneratedEnvelope) {
    WireMessage message;
    message.mutable_status()->set_healthy(true);
    std::string bytes;
    ASSERT_TRUE(message.SerializeToString(&bytes));

    const auto payload = decode(bytes);
    const auto* status = std::get_if<Status>(&payload);
    ASSERT_NE(status, nullptr);
    EXPECT_TRUE(status->healthy);
}

TEST(ApplicationMessage, RejectsEnvelopeWithoutPayload) {
    const WireMessage message;
    std::string bytes;
    ASSERT_TRUE(message.SerializeToString(&bytes));
    EXPECT_THROW(decode(bytes), std::runtime_error);
}

} // namespace
