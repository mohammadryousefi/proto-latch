#ifndef EXAMPLE_PROJECT_TELEMETRY_SENSORS_READING_HPP
#define EXAMPLE_PROJECT_TELEMETRY_SENSORS_READING_HPP

#include <cstdint>

namespace example_project::telemetry::sensors {

struct Reading {
    std::uint32_t sensorId = 0;
    std::int32_t value = 0;
};

} // namespace example_project::telemetry::sensors

#endif
