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

The example builds `protobuf_templates_example`, a small static library that
maps a `Reading` to and from a generated Protobuf message using two `Codec`
specializations. It requires the Protobuf C++ runtime and a matching `protoc`.

```sh
cmake -S . -B build-example -DPROTOBUF_TEMPLATES_BUILD_EXAMPLE=ON
cmake --build build-example --config Release
ctest --test-dir build-example -C Release --output-on-failure
```

If Protobuf is installed outside CMake's search paths, pass its install prefix
as `CMAKE_PREFIX_PATH`. In CLion, add `-DPROTOBUF_TEMPLATES_BUILD_EXAMPLE=ON`
to the CMake profile options and select the `protobuf_templates_example_tests`
Google Test configuration.
The suite checks both directions against the generated message class and is
registered with the rest of the project's tests when `BUILD_TESTING` is enabled.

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
