# WireFlow

WireFlow maps application objects to Protobuf messages and back in C++ and
Python. It provides a header-only C++17 library and a native Python companion.
The application supplies the schemas and codec mappings. It uses Protobuf to
serialize and parse messages and owns routing and delivery.

## Documentation

- [C++ guide](docs/cpp.md) covers CMake integration, payload codecs, and `oneof` bindings.
- [Python guide](docs/python.md) covers installations, registration, and the shared Protobuf example.
- [API reference](docs/api.md) shows how to generate C++ and Python API docs and links to the CMake generation reference.
- [Changelog](CHANGELOG.md) lists changes by release.
- [Release guide](docs/release.md) covers building and checking the distribution files.

## CMake

The CMake build requires CMake 3.16 or newer and a C++17 compiler. The
top-level build includes `wireflow_check`, a small executable that exercises
the default `Codec`. Build it and install the header-only package with these
commands.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --config Release
cmake --install build --config Release --prefix /path/to/install
```

Set `CMAKE_PREFIX_PATH` for the parent project if the install prefix is outside
CMake's default search paths. The parent can then find the package or bring the
source tree in with `add_subdirectory`.

```cmake
find_package(WireFlow CONFIG REQUIRED)
# For a source checkout, use add_subdirectory(path/to/WireFlow)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE WireFlow::WireFlow)

wireflow_add_protobuf(my_app
    PROTO_ROOT proto
    PROTOS proto/sensors/reading.proto proto/application_message.proto
)
wireflow_add_codecs(my_app SOURCES src/payload_codecs.cpp)
```

- `wireflow_add_protobuf` discovers Protobuf C++ and `protoc`, generates
  and compiles C++ code in the parent's build tree, and links the Protobuf
  runtime into the target. With `PROTO_ROOT proto`, include generated headers
  as `"sensors/reading.pb.h"`. The default root is the calling source directory.
  Use `IMPORT_DIRS` for extra schema search paths and `DEPENDS` to track
  imported schema files outside the call's `PROTOS` list. If an imported schema
  needs generated C++ code, add it to `PROTOS` in a call using its schema root.
- `wireflow_add_codecs` compiles the parent's specialization source
  files. Include the header declaring each explicit `Codec<Input, Output>`
  specialization before calling it. Put its `process` definitions in the
  attached source file.
- Without CMake integration, add the package's `include/` directory to the
  parent's include paths. Build and link the generated Protobuf code in the
  parent as usual.

## C++ codecs

Include `<wireflow/codec.hpp>` to use `Codec<Input, Output>` and
`wireflow::convert<Input, Output>(value)`. The default codec constructs `Output`
from the input. Define a specialization for each direction that needs custom
field mapping.

For an application with both envelope codecs defined, the conversion calls
look like this.

```cpp
auto message = wireflow::convert<Payload, ApplicationMessage>(payload);
auto decoded = wireflow::convert<ApplicationMessage, Payload>(message);
```

`convert` preserves the value category of a direct argument. Shared pointers
lend a const pointee for the call. A null shared pointer throws
`std::invalid_argument`.

For a generated Protobuf `oneof` envelope, include
`<wireflow/envelope_codec.hpp>` and bind the domain type to a field once.
Declare the binding at namespace scope before using it.

```cpp
#include <wireflow/envelope_codec.hpp>

template <>
struct wireflow::EnvelopeBinding<Reading, ApplicationMessage>
    : wireflow::EnvelopeField<WireReading, ApplicationMessage::kReadingFieldNumber> {};

auto envelope = wireflow::convert<Reading, ApplicationMessage>(Reading{731, -28});
auto reading = wireflow::convert<ApplicationMessage, Reading>(envelope);
```

The binding delegates to `Codec<Reading, WireReading>` and
`Codec<WireReading, Reading>` for field mapping. It uses full Protobuf message
descriptors and reflection to access the field. An invalid binding or an
envelope without the expected arm throws `std::invalid_argument` when you
attempt the conversion.

## Unit tests

Configure and build the tests, then run the GoogleTest cases through CTest.

```sh
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-tests --config Release
cmake -E chdir build-tests ctest -C Release --output-on-failure
```

The base tests exercise codecs with ordinary C++ types. CMake uses an
installed GoogleTest package or fetches the pinned version when configuring
the tests. Pass `-R <pattern>` to CTest to select individual cases. Set
`BUILD_TESTING=OFF` at configure time to omit the test target.

## Protobuf example

The example uses `example_project` as the application namespace and `wire`
for generated payload types. Each module owns its schema. The application
collects those schemas in one `application_message.proto`.

| Purpose | Example |
| --- | --- |
| Domain type | `example_project::telemetry::sensors::Reading` |
| Generated payload | `example_project::telemetry::sensors::wire::Reading` |
| Generated application envelope | `application_messages::example_project::ApplicationMessage` |
| C++ message definition | `example_project::messaging::Payload`, a variant of `Reading` and `Status` |
| Send and receive interface | `example_project::messaging::MessageChannel` |

```text
proto/
  example_project/telemetry/sensors/reading.proto
  example_project/diagnostics/health/status.proto
  application_messages/example_project/application_message.proto
```

The envelope imports both module schemas and gives each payload a field number.

```proto
message ApplicationMessage {
  oneof payload {
    .example_project.telemetry.sensors.wire.Reading reading = 1;
    .example_project.diagnostics.health.wire.Status status = 2;
  }
}
```

The C++ example binds `Reading` and `Status` to their envelope fields. The
application converts its `Payload` variant by selecting the corresponding
binding. Its messaging code uses the generated Protobuf methods to serialize
and parse the envelope. The application's `MessageChannel` sends both payloads
over an in-memory transport and dispatches the converted objects to a handler.

The example requires the Protobuf C++ runtime and a matching `protoc`.

```sh
cmake -S . -B build-example -DCMAKE_BUILD_TYPE=Release -DWIREFLOW_BUILD_EXAMPLE=ON
cmake --build build-example --config Release
cmake -E chdir build-example ctest -C Release --output-on-failure
```

If Protobuf is installed outside CMake's search paths, pass its install prefix
as `CMAKE_PREFIX_PATH`. See the [C++ guide](docs/cpp.md#run-the-bundled-demo)
for the location of `wireflow_example_app`. CTest runs the example and base
library cases when `BUILD_TESTING` is enabled.

The [cross-language test](docs/python.md#test-a-c-and-python-round-trip)
exchanges serialized envelopes between C++ and Python. It runs with either
CTest or `unittest`.

## Python companion

The companion targets Python 3.7 or newer. Its distribution name is
`wireflow-protobuf`, and its import package is `wireflow`. Install from the
repository root.

```sh
python -m pip install ./python
python -m unittest discover -s python/tests -v
```

Each `Codec` instance holds directional mappings for one application. Use
`register_pair` to group the two payload conversions and optionally bind an
envelope field in the same registration.

```python
from wireflow import Codec

codec = Codec()

@codec.register_pair(Reading, WireReading, envelope=ApplicationMessage, field="reading")
class ReadingCodec:
    @staticmethod
    def to_wire(reading: Reading) -> WireReading:
        return WireReading(sensor_id=reading.sensor_id, value=reading.value)

    @staticmethod
    def from_wire(message: WireReading) -> Reading:
        return Reading(sensor_id=message.sensor_id, value=message.value)

envelope = codec.convert(Reading(731, -28), ApplicationMessage)
reading = codec.convert(envelope, Reading)
```

If the two mapping functions already exist, use the regular call form.

```python
codec.register_pair(
    Reading, WireReading, to_wire, from_wire, envelope=ApplicationMessage, field="reading"
)
```

Omit `envelope` and `field` to register just the `Reading ↔ WireReading` pair.
Use `register(Source, Target)` to register one direction at a time. To bind an
existing payload pair to another generated envelope, call `register_envelope`
with its `oneof` field.

```python
codec.register_envelope(Reading, WireReading, ArchiveMessage, field="reading")
```

Converting an envelope to `Reading` raises `ValueError` if its active field is
different or unset. An application that accepts several payload types can use
`WhichOneof()` to choose the destination type before calling `convert`.

The [Python example](examples/protobuf_example/python/example.py) runs the same
`ApplicationMessage` envelope and `oneof` as the C++ demo. It calls
`SerializeToString()` and `FromString()` on the generated message and handles
delivery in the example app. Install the Python Protobuf runtime, generate the
modules from the shared schemas, and run the loopback from the repository root.
Use a `protoc` compatible with your Python runtime. The default backend in
Protobuf 4.21 requires `protoc` 3.19 or newer.

```powershell
python -m pip install ./python 'protobuf>=4.21'
$schema = 'examples/protobuf_example/proto'
New-Item -ItemType Directory -Path build-python -Force | Out-Null
protoc "--proto_path=$schema" --python_out=build-python `
    "$schema/application_messages/example_project/application_message.proto" `
    "$schema/example_project/telemetry/sensors/reading.proto" `
    "$schema/example_project/diagnostics/health/status.proto"
$env:PYTHONPATH = (Resolve-Path build-python).Path
python examples/protobuf_example/python/example.py
python -m unittest discover -s examples/protobuf_example/python -v
```
