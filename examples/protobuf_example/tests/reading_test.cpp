#include <gtest/gtest.h>
#include <protobuf_templates_example/reading.hpp>

#include <stdexcept>
#include <string>

#include "example_project/telemetry/sensors/reading.pb.h"

namespace {

using protobuf_templates_example::decode;
using protobuf_templates_example::encode;
using protobuf_templates_example::Reading;
using WireReading = example_project::telemetry::sensors::wire::Reading;

TEST(ProtobufReading, RoundTripPreservesFields) {
    const Reading original{731, -28};
    const Reading decoded = decode(encode(original));
    EXPECT_EQ(decoded.sensorId, original.sensorId);
    EXPECT_EQ(decoded.value, original.value);
}

TEST(ProtobufReading, GeneratedMessageReadsEncodedBytes) {
    const Reading original{731, -28};
    WireReading parsed;
    ASSERT_TRUE(parsed.ParseFromString(encode(original)));
    EXPECT_EQ(parsed.sensor_id(), original.sensorId);
    EXPECT_EQ(parsed.value(), original.value);
}

TEST(ProtobufReading, DecodesBytesFromGeneratedMessage) {
    WireReading message;
    message.set_sensor_id(927);
    message.set_value(180);
    std::string bytes;
    ASSERT_TRUE(message.SerializeToString(&bytes));

    const Reading decoded = decode(bytes);
    EXPECT_EQ(decoded.sensorId, message.sensor_id());
    EXPECT_EQ(decoded.value, message.value());
}

TEST(ProtobufReading, RejectsTruncatedField) {
    // This input ends immediately after the sensor_id field tag.
    const std::string truncatedReading(1, '\x08');
    EXPECT_THROW(decode(truncatedReading), std::runtime_error);
}

} // namespace
