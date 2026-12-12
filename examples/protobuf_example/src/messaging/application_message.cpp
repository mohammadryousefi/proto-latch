#include <example_project/messaging/application_message.hpp>
#include <protobuf_templates_example/reading.hpp>

#include <protobuf_templates/codec.hpp>
#include <protobuf_templates/serialization.hpp>

#include <stdexcept>

#include "application_messages/example_project/application_message.pb.h"
#include "example_project/diagnostics/health/status.pb.h"
#include "example_project/telemetry/sensors/reading.pb.h"

namespace {

using example_project::diagnostics::health::Status;
using example_project::telemetry::sensors::Reading;
using protobuf_templates::convert;
using protobuf_templates::deserialize;
using protobuf_templates::serialize;
using WireApplicationMessage = application_messages::example_project::ApplicationMessage;
using WireReading = example_project::telemetry::sensors::wire::Reading;
using WireStatus = example_project::diagnostics::health::wire::Status;

} // namespace

template <>
class Codec<Reading, WireReading> {
public:
    static WireReading process(const Reading& reading) {
        WireReading message;
        message.set_sensor_id(reading.sensorId);
        message.set_value(reading.value);
        return message;
    }
};

template <>
class Codec<WireReading, Reading> {
public:
    static Reading process(const WireReading& message) {
        return Reading{message.sensor_id(), message.value()};
    }
};

template <>
class Codec<Status, WireStatus> {
public:
    static WireStatus process(const Status& status) {
        WireStatus message;
        message.set_healthy(status.healthy);
        return message;
    }
};

template <>
class Codec<WireStatus, Status> {
public:
    static Status process(const WireStatus& message) {
        return Status{message.healthy()};
    }
};

namespace {

void setPayload(WireApplicationMessage& message, const Reading& reading) {
    *message.mutable_reading() = convert<Reading, WireReading>(reading);
}

void setPayload(WireApplicationMessage& message, const Status& status) {
    *message.mutable_status() = convert<Status, WireStatus>(status);
}

} // namespace

namespace example_project::messaging {

std::string encode(const Payload& message) {
    WireApplicationMessage wireMessage;
    std::visit([&wireMessage](const auto& payload) { setPayload(wireMessage, payload); }, message);
    return serialize(wireMessage);
}

Payload decode(const std::string& bytes) {
    const auto wireMessage = deserialize<WireApplicationMessage>(bytes);
    switch (wireMessage.payload_case()) {
    case WireApplicationMessage::kReading:
        return convert<WireReading, Reading>(wireMessage.reading());
    case WireApplicationMessage::kStatus:
        return convert<WireStatus, Status>(wireMessage.status());
    case WireApplicationMessage::PAYLOAD_NOT_SET:
        break;
    }
    throw std::runtime_error("Application message has no supported payload");
}

} // namespace example_project::messaging

namespace protobuf_templates_example {

std::string encode(const Reading& reading) {
    return serialize(convert<Reading, WireReading>(reading));
}

Reading decode(const std::string& bytes) {
    return convert<WireReading, Reading>(deserialize<WireReading>(bytes));
}

} // namespace protobuf_templates_example
