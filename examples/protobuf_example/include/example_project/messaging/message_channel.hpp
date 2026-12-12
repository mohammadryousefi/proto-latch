#ifndef EXAMPLE_PROJECT_MESSAGING_MESSAGE_CHANNEL_HPP
#define EXAMPLE_PROJECT_MESSAGING_MESSAGE_CHANNEL_HPP

#include <functional>
#include <string>

#include "application_message.hpp"

namespace example_project::messaging {

class MessageChannel {
public:
    using SendBytes = std::function<void(std::string)>;
    using ReceivePayload = std::function<void(Payload)>;

    MessageChannel(SendBytes sendBytes, ReceivePayload onMessage);

    void send(const Payload& message) const;
    void receive(const std::string& bytes) const;

private:
    SendBytes sendBytes_;
    ReceivePayload onMessage_;
};

} // namespace example_project::messaging

#endif
