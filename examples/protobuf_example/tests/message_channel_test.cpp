#include <example_project/messaging/message_channel.hpp>
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

using example_project::diagnostics::health::Status;
using example_project::messaging::MessageChannel;
using example_project::messaging::Payload;
using example_project::telemetry::sensors::Reading;

TEST(MessageChannel, SendsAndReceivesBothPayloadAlternatives) {
    std::vector<std::string> packets;
    std::vector<Payload> received;
    const MessageChannel channel(
        [&](std::string bytes) { packets.push_back(std::move(bytes)); },
        [&](Payload payload) { received.push_back(std::move(payload)); });

    channel.send(Reading{87, -4});
    channel.send(Status{true});
    ASSERT_EQ(packets.size(), 2u);
    EXPECT_TRUE(received.empty());

    for (const auto& packet : packets) {
        channel.receive(packet);
    }

    ASSERT_EQ(received.size(), 2u);
    const auto* reading = std::get_if<Reading>(&received[0]);
    ASSERT_NE(reading, nullptr);
    EXPECT_EQ(reading->sensorId, 87u);
    EXPECT_EQ(reading->value, -4);
    const auto* status = std::get_if<Status>(&received[1]);
    ASSERT_NE(status, nullptr);
    EXPECT_TRUE(status->healthy);
}

TEST(MessageChannel, RejectsMalformedBytesBeforeInvokingReceiver) {
    bool received = false;
    const MessageChannel channel([](std::string) {}, [&](Payload) { received = true; });

    // The packet ends immediately after the reading field tag.
    const std::string truncated(1, '\x0a');
    EXPECT_THROW(channel.receive(truncated), std::runtime_error);
    EXPECT_FALSE(received);
}

TEST(MessageChannel, RequiresSenderAndReceiver) {
    EXPECT_THROW(MessageChannel({}, [](Payload) {}), std::invalid_argument);
    EXPECT_THROW(MessageChannel([](std::string) {}, {}), std::invalid_argument);
}

} // namespace
