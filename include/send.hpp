#ifndef CPP_PROTOBUF_TEMPLATES_SEND_HPP
#define CPP_PROTOBUF_TEMPLATES_SEND_HPP

#include <cstdint>
#include <utility>

#include "protobuf_templates/serialization.hpp"

namespace protobuf_templates {

// Specialize for a default byte transport for Message.
template <typename Message>
struct Transport;

} // namespace protobuf_templates

// The sender receives bytes valid for the duration of its call.
template <typename Object, typename Message, typename Value,
          typename Sender = protobuf_templates::Transport<Message>>
std::uint32_t send(Value&& object, Sender&& sender = Sender{}) {
    const Message message = protobuf_templates::convert<Object, Message>(
        std::forward<Value>(object));
    const auto bytes = protobuf_templates::serialize(message);
    return std::forward<Sender>(sender)(bytes);
}

template <typename Message, typename Object, typename Value>
Object callback(const Value& message) {
    const Message& input = protobuf_templates::detail::inputValue(message);
    return Codec<Message, Object>::process(input);
}

#endif
