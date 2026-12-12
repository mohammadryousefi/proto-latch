#include <example_project/messaging/message_channel.hpp>

#include <iostream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

using example_project::diagnostics::health::Status;
using example_project::messaging::MessageChannel;
using example_project::messaging::Payload;
using example_project::telemetry::sensors::Reading;

void print(const Reading& reading) {
    std::cout << "Sensor " << reading.sensorId << " reported " << reading.value << '\n';
}

void print(const Status& status) {
    std::cout << "Diagnostics " << (status.healthy ? "healthy" : "unhealthy") << '\n';
}

} // namespace

int main() {
    std::vector<std::string> packets;
    const MessageChannel channel(
        [&packets](std::string bytes) { packets.push_back(std::move(bytes)); },
        [](const Payload& message) {
            std::visit([](const auto& payload) { print(payload); }, message);
        });

    channel.send(Reading{731, -28});
    channel.send(Status{true});

    for (const auto& packet : packets) {
        channel.receive(packet);
    }
}
