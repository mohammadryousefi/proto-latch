#ifndef PROTOLATCH_EXAMPLE_READING_HPP
#define PROTOLATCH_EXAMPLE_READING_HPP

#include <example_project/telemetry/sensors/reading.hpp>

#include <string>

namespace protolatch_example {

using Reading = example_project::telemetry::sensors::Reading;

std::string encode(const Reading& reading);
Reading decode(const std::string& bytes);

} // namespace protolatch_example

#endif
