#ifndef CPP_PROTOBUF_TEMPLATES_SERIALIZATION_HPP
#define CPP_PROTOBUF_TEMPLATES_SERIALIZATION_HPP

#include <stdexcept>
#include <string>

#include "codec.hpp"

namespace protobuf_templates {

template <typename Value>
std::string serialize(const Value& value) {
    const auto& message = detail::inputValue(value);
    std::string bytes;
    if (!message.IsInitialized() || !message.SerializeToString(&bytes)) {
        throw std::runtime_error("Protobuf serialization failed");
    }
    return bytes;
}

template <typename Message>
Message deserialize(const std::string& bytes) {
    Message message;
    if (!message.ParseFromString(bytes)) {
        throw std::runtime_error("Protobuf parsing failed");
    }
    return message;
}

} // namespace protobuf_templates

#endif
