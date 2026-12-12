#ifndef PROTOBUF_TEMPLATES_EXAMPLE_READING_HPP
#define PROTOBUF_TEMPLATES_EXAMPLE_READING_HPP

#include <cstdint>
#include <string>

namespace protobuf_templates_example {

struct Reading {
    std::uint32_t sensorId = 0;
    std::int32_t value = 0;
};

std::string encode(const Reading& reading);
Reading decode(const std::string& bytes);

} // namespace protobuf_templates_example

#endif
