#include <protobuf_templates_example/reading.hpp>

#include <protobuf_templates/codec.hpp>
#include <protobuf_templates/serialization.hpp>

#include "example/reading.pb.h"

using protobuf_templates_example::Reading;
using WireReading = protobuf_templates_example::wire::Reading;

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

namespace protobuf_templates_example {

std::string encode(const Reading& reading) {
    return protobuf_templates::serialize(
        protobuf_templates::convert<Reading, WireReading>(reading));
}

Reading decode(const std::string& bytes) {
    return protobuf_templates::convert<WireReading, Reading>(
        protobuf_templates::deserialize<WireReading>(bytes));
}

} // namespace protobuf_templates_example
