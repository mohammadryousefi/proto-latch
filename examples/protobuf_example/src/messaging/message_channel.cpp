#include <example_project/messaging/message_channel.hpp>

#include <stdexcept>
#include <utility>

namespace example_project::messaging {

MessageChannel::MessageChannel(SendBytes sendBytes, ReceivePayload onMessage)
    : sendBytes_(std::move(sendBytes)), onMessage_(std::move(onMessage)) {
    if (!sendBytes_ || !onMessage_) {
        throw std::invalid_argument("MessageChannel requires send and receive callbacks");
    }
}

void MessageChannel::send(const Payload& message) const {
    sendBytes_(encode(message));
}

void MessageChannel::receive(const std::string& bytes) const {
    onMessage_(decode(bytes));
}

} // namespace example_project::messaging
