# ProtobufTemplates

A header-only C++17 package for serializing Protobuf messages and adapting them
to a project's communications interface. The parent project supplies its
`.proto` files, generated message types, transport, and application-specific
`Codec` specializations.

## CMake

Open this directory as a CMake project in CLion and select
`protobuf_templates_check` to build and run a small check of the public
headers and default `Codec`. The check requires a C++17 compiler and does
not require Protobuf. It is available when configuring this directory as
the top-level project.

To build the check and install the header-only package from the command line,
run the following commands.

```sh
cmake -S . -B build
cmake --build build --config Release
cmake --install build --config Release --prefix /path/to/install
```

Set `CMAKE_PREFIX_PATH` for the parent project if the install prefix is outside
CMake's default search paths. The parent can then find the package or bring the
source tree in with `add_subdirectory`.

```cmake
find_package(ProtobufTemplates CONFIG REQUIRED)
# For a source checkout, use add_subdirectory(path/to/ProtobufTemplates)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE ProtobufTemplates::ProtobufTemplates)

protobuf_templates_add_protos(my_app
    PROTO_ROOT proto
    PROTOS proto/wire/comms.proto proto/wire/envelope.proto
)
protobuf_templates_add_codecs(my_app SOURCES src/payload_codecs.cpp)
```

- `protobuf_templates_add_protos` discovers Protobuf C++ and `protoc`, generates
  and compiles C++ code in the parent's build tree, and links the Protobuf
  runtime into the target. With `PROTO_ROOT proto`, include generated headers
  as `"wire/comms.pb.h"`. The default root is the calling source directory.
  Use `IMPORT_DIRS` for extra schema search paths and `DEPENDS` to track
  imported schema files outside the call's `PROTOS` list. If an imported schema
  needs generated C++ code, add it to `PROTOS` in a call using its schema root.
- `protobuf_templates_add_codecs` compiles the parent's specialization source
  files. Include the header declaring each explicit `Codec<Input, Output>`
  specialization before calling it. Put its `process` definitions in the
  attached source file.
- Without CMake integration, add the package's `include/` directory to the
  parent's include paths. Build and link the generated Protobuf code in the
  parent as usual. The CMake helpers require CMake 3.21 or newer.

## Unit tests

Run **All CTest** in CLion to see each case and its pass or fail result. To run
one GoogleTest case, use the gutter icon beside its `TEST` definition. You can
also run all cases through CTest from the command line after building.

```sh
ctest --test-dir build -C Release --output-on-failure
```

The base tests use small message doubles and run without Protobuf or `protoc`.
CMake uses an installed GoogleTest package or fetches the pinned version when
configuring the tests.
When running CTest from a Windows shell with MinGW, include the toolchain's
`bin` directory on `PATH` so Windows can load the C++ runtime.
Set `BUILD_TESTING=OFF` at configure time to omit the test target.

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

The C++ domain headers live under their module directories. The messaging code
maps domain types to and from the envelope using `Codec` specializations.
`MessageChannel::send` encodes a payload and passes the bytes to the transport
callback. The transport calls `MessageChannel::receive` with one complete
message, and the channel decodes it before calling the application handler.
The example app sends both payloads over an in-memory transport.

The example requires the Protobuf C++ runtime and a matching `protoc`.

```sh
cmake -S . -B build-example -DPROTOBUF_TEMPLATES_BUILD_EXAMPLE=ON
cmake --build build-example --config Release
ctest --test-dir build-example -C Release --output-on-failure
```

If Protobuf is installed outside CMake's search paths, pass its install prefix
as `CMAKE_PREFIX_PATH`. In CLion, add `-DPROTOBUF_TEMPLATES_BUILD_EXAMPLE=ON`
to the CMake profile options and run `protobuf_templates_example_app`.
Run **All CTest** to see the example's Protobuf and transport cases alongside
the base library cases when `BUILD_TESTING` is enabled.

## Python companion

Install the companion into your Python 3.7 or newer environment from the
repository root.

```sh
python -m pip install ./python
python -m unittest discover -s python/tests -v
```

Each `Codec` instance holds directional mappings for one application. Define
your domain dataclasses in Python and register a conversion in each direction
for the corresponding generated message type. `send` converts and serializes
the object before calling your transport. `callback` creates a byte receiver
that parses the message, converts it to the requested domain type, and calls
your application handler. Python runs the registered Python functions and
exchanges Protobuf bytes with the C++ application.

```python
from protobuf_templates import Codec, callback, send

codec = Codec()

@codec.register(Reading, WireReading)
def to_wire(reading: Reading) -> WireReading:
    return WireReading(sensor_id=reading.sensor_id, value=reading.value)

@codec.register(WireReading, Reading)
def from_wire(message: WireReading) -> Reading:
    return Reading(sensor_id=message.sensor_id, value=message.value)

receive = callback(WireReading, Reading, handle_reading, codec=codec)
send(Reading(731, -28), WireReading, send_bytes, codec=codec)
```

The [Python example](examples/protobuf_example/python/example.py) runs the same
`ApplicationMessage` envelope and `oneof` as the C++ demo. Generate the modules
from the shared schemas and run the Python loopback from the repository root.
Use the full path to `protoc` if your shell cannot find it.

```powershell
$schema = 'examples/protobuf_example/proto'
New-Item -ItemType Directory -Path build-python -Force | Out-Null
protoc "--proto_path=$schema" --python_out=build-python `
    "$schema/application_messages/example_project/application_message.proto" `
    "$schema/example_project/telemetry/sensors/reading.proto" `
    "$schema/example_project/diagnostics/health/status.proto"
$env:PYTHONPATH = (Resolve-Path build-python).Path
python examples/protobuf_example/python/example.py
```

## Serialization and routing

`protobuf_templates/serialization.hpp` provides `serialize(message)` and
`deserialize<Message>(bytes)`. The latter returns the parsed message by
value. Failed serialization or parsing throws `std::runtime_error`.

`protobuf_templates/codec.hpp` provides the directional
`Codec<Input, Output>` customization and `convert<Input, Output>(value)`.
The default codec constructs `Output` from the input. Specialize each
direction that needs custom mapping.

Pass mutable lvalues, const lvalues, rvalues, or `std::shared_ptr` to a single
object. `convert` preserves the direct argument's value category. Shared
pointers lend a const pointee for the call, and a null shared pointer throws
`std::invalid_argument`.

`protobuf_templates/comms.hpp` assumes the parent's `Comms` message has
`id_from`, `id_to`, and a `bytes innerpayload` field. The parent's
`CommsEnvelope` can use a `oneof` so the receiving application decides how
each variant is handled.

```cpp
#include <protobuf_templates/comms.hpp>

// Uses the parent project's generated types and transport.
auto comms = protobuf_templates::makeComms<Comms>(from, to, envelope);
transport.sendComms(comms);

transport.registerCommsCallback(
    protobuf_templates::makeCommsCallback<CommsEnvelope>(
        [&router](const Comms& incoming, CommsEnvelope envelope) {
            router.dispatch(incoming.id_from(), incoming.id_to(), std::move(envelope));
        }));
```

The callback parses the inner envelope before calling the supplied handler.
Handlers can also take the envelope by const reference. Handle parsing
exceptions according to the transport's callback contract. Use
`unpackEnvelope<CommsEnvelope>(incoming)` to parse inside an existing callback.
The router owns the policy for an unset or unknown `oneof` case.

Consumers of the byte-oriented `send<Object, Message>` and
`callback<Message, Object>` functions can continue to include `<send.hpp>`.
