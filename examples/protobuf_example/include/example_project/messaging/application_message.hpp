#ifndef EXAMPLE_PROJECT_MESSAGING_APPLICATION_MESSAGE_HPP
#define EXAMPLE_PROJECT_MESSAGING_APPLICATION_MESSAGE_HPP

#include <example_project/diagnostics/health/status.hpp>
#include <example_project/telemetry/sensors/reading.hpp>

#include <string>
#include <variant>

namespace example_project::messaging {

using Payload = std::variant<telemetry::sensors::Reading, diagnostics::health::Status>;

std::string encode(const Payload& message);
Payload decode(const std::string& bytes);

} // namespace example_project::messaging

#endif
