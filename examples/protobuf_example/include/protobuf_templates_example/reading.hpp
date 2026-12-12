#ifndef PROTOBUF_TEMPLATES_EXAMPLE_READING_HPP
#define PROTOBUF_TEMPLATES_EXAMPLE_READING_HPP

#include <example_project/telemetry/sensors/reading.hpp>

#include <string>

namespace protobuf_templates_example {

using Reading = example_project::telemetry::sensors::Reading;

std::string encode(const Reading& reading);
Reading decode(const std::string& bytes);

} // namespace protobuf_templates_example

#endif
