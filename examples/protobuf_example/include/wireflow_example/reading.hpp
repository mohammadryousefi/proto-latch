#ifndef WIREFLOW_EXAMPLE_READING_HPP
#define WIREFLOW_EXAMPLE_READING_HPP

#include <example_project/telemetry/sensors/reading.hpp>

#include <string>

namespace wireflow_example {

using Reading = example_project::telemetry::sensors::Reading;

std::string encode(const Reading& reading);
Reading decode(const std::string& bytes);

} // namespace wireflow_example

#endif
