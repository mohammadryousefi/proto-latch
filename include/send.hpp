#ifndef WIREFLOW_SEND_HPP
#define WIREFLOW_SEND_HPP

#include <cstdint>
#include <utility>

#include "wireflow/serialization.hpp"

namespace wireflow {

// Specialize for a default byte transport for Message.
template <typename Message>
struct Transport;

} // namespace wireflow

// The sender receives bytes valid for the duration of its call.
template <typename Object, typename Message, typename Value,
          typename Sender = wireflow::Transport<Message>>
std::uint32_t send(Value&& object, Sender&& sender = Sender{}) {
    const Message message = wireflow::convert<Object, Message>(
        std::forward<Value>(object));
    const auto bytes = wireflow::serialize(message);
    return std::forward<Sender>(sender)(bytes);
}

template <typename Message, typename Object, typename Value>
Object callback(const Value& message) {
    const Message& input = wireflow::detail::inputValue(message);
    return Codec<Message, Object>::process(input);
}

#endif
