# ProtoLatch C++ guide

ProtoLatch converts application objects to and from generated message objects.
Your application supplies the schemas and decides how to serialize, parse, and
deliver the messages.

## Add ProtoLatch to your project

The core header requires C++17. The CMake package and build helpers require
CMake 3.16 or newer. For an installed copy, add its prefix to
`CMAKE_PREFIX_PATH` and use the exported target.

```cmake
find_package(ProtoLatch 0.1 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ProtoLatch::ProtoLatch)
```

To build from a checkout inside your project, use
`add_subdirectory(external/ProtoLatch)` in place of `find_package`. Both setups
provide `ProtoLatch::ProtoLatch` and the build helpers below.

## Convert a value

Include `<protolatch/codec.hpp>`. `protolatch::convert<Input, Output>(value)` selects
`Codec<Input, Output>`. The default codec constructs `Output` from the supplied
value, so ordinary C++ types work with the core header alone.

```cpp
#include <protolatch/codec.hpp>

const auto number = protolatch::convert<int, long>(42);
```

Conversion preserves the value category of a direct argument. Passing a
`std::shared_ptr<T>` lends the codec a `const T&` for the call. A null shared
pointer raises `std::invalid_argument`. A codec that returns a view must respect
the lifetime of its input.

## Map an application type and bind a `oneof`

Create a schema at `proto/readings.proto`.

```proto
syntax = "proto3";
package example.wire;

message Reading {
  uint32 sensor_id = 1;
  sint32 value = 2;
}

message ApplicationMessage {
  oneof payload {
    Reading reading = 1;
  }
}
```

Create your executable or library target before calling `protolatch_add_protobuf`.
For a project that uses an installed ProtoLatch package, put this in its
`CMakeLists.txt`.

```cmake
cmake_minimum_required(VERSION 3.16)
project(ReadingApp LANGUAGES CXX)

find_package(ProtoLatch 0.1 CONFIG REQUIRED)
add_executable(my_app main.cpp)
protolatch_add_protobuf(my_app PROTO_ROOT proto PROTOS proto/readings.proto)
```

The helper runs `protoc`, adds the generated C++ sources and include directory
to `my_app`, and links ProtoLatch and `protobuf::libprotobuf`. It requires
`protobuf::protoc` and a matching C++ runtime. Add your Protobuf install prefix
to `CMAKE_PREFIX_PATH` if CMake needs help finding it. The generated files sit
under `protolatch/<target>` in the calling build directory and preserve the path
relative to `PROTO_ROOT`. Here the include is `"readings.pb.h"`.

Paths in the helper are relative to the calling source directory.
`PROTO_ROOT` defaults to that directory. `IMPORT_DIRS` passes additional
schema search paths to `protoc`, and `DEPENDS` makes changes to externally
maintained imports trigger regeneration. List schemas that need their own
generated C++ in `PROTOS` under the appropriate schema root. Generated sources,
include paths, and link dependencies are attached to the target privately.

Put the following in `main.cpp`. Define one `Codec` specialization for each
payload direction and use a single `EnvelopeBinding` to reuse both with the
generated envelope.

```cpp
#include <protolatch/envelope_codec.hpp>
#include "readings.pb.h"

#include <cstdint>
#include <string>

struct Reading {
    std::uint32_t sensorId;
    std::int32_t value;
};

using WireReading = example::wire::Reading;
using ApplicationMessage = example::wire::ApplicationMessage;

template <>
struct Codec<Reading, WireReading> {
    static WireReading process(const Reading& reading) {
        WireReading message;
        message.set_sensor_id(reading.sensorId);
        message.set_value(reading.value);
        return message;
    }
};

template <>
struct Codec<WireReading, Reading> {
    static Reading process(const WireReading& message) {
        return Reading{message.sensor_id(), message.value()};
    }
};

template <>
struct protolatch::EnvelopeBinding<Reading, ApplicationMessage>
    : protolatch::EnvelopeField<WireReading, ApplicationMessage::kReadingFieldNumber> {};

int main() {
    const auto envelope = protolatch::convert<Reading, ApplicationMessage>(Reading{731, -28});

    std::string packet;
    if (!envelope.SerializeToString(&packet)) {
        return 1;
    }

    ApplicationMessage incoming;
    if (!incoming.ParseFromString(packet)) {
        return 1;
    }

    const auto reading = protolatch::convert<ApplicationMessage, Reading>(incoming);
    return reading.sensorId == 731 && reading.value == -28 ? 0 : 1;
}
```

Declare specializations at namespace scope before their first use. When codec
definitions live in separate source files, put the specialization declarations
in a header and attach the implementations with
`protolatch_add_codecs(my_app SOURCES src/reading_codec.cpp)`. This helper adds
the supplied files to the existing target and links `ProtoLatch::ProtoLatch`.

The envelope helper uses full Protobuf descriptors and reflection. Its field
must be a message member of a `oneof` with the specified wire type. An invalid
binding, or an incoming envelope with the expected arm unset, raises
`std::invalid_argument`. For an envelope that can carry several payloads, the
application can inspect `payload_case()` and select the destination type before
calling `convert`.

## Reuse a payload type across channels

The bundled `ReadingChannels` message has a `channel` oneof with `live` and
`last` fields of the same `WireReading` type. The field in use identifies the
channel. Give `Reading` an automatic binding for `live` and pass the generated
field number explicitly for `last`. Both paths reuse the same payload codecs.

```cpp
using ReadingChannels = application_messages::example_project::ReadingChannels;

template <>
struct protolatch::EnvelopeBinding<Reading, ReadingChannels>
    : protolatch::EnvelopeField<WireReading, ReadingChannels::kLiveFieldNumber> {};

auto live = protolatch::convert<Reading, ReadingChannels>(reading);
auto last = protolatch::to_envelope<
    ReadingChannels, WireReading, ReadingChannels::kLastFieldNumber>(reading);

auto live_reading = protolatch::convert<ReadingChannels, Reading>(live);
auto last_reading = protolatch::from_envelope<
    Reading, WireReading, ReadingChannels::kLastFieldNumber>(last);
```

If your receiver accepts both channels, inspect `channel_case()` before
decoding and keep that value if the caller needs to know the channel.
Both decoding paths check that the selected arm is active.

## Run the bundled demo

From the ProtoLatch repository root, configure the example and build it with a
Protobuf installation available to CMake.

```sh
cmake -S . -B build-example -DCMAKE_BUILD_TYPE=Release -DPROTOLATCH_BUILD_EXAMPLE=ON
cmake --build build-example --config Release
cmake -E chdir build-example ctest -C Release --output-on-failure
```

Run `protolatch_example_app` from `build-example/examples/protobuf_example`.
A multi-config generator places it in the `Release` subdirectory. The
application serializes `Reading` and `Status` envelopes, delivers them through
an in-memory channel, and dispatches the converted objects to its receiver.
