# CMake and Protobuf generation API

ProtoLatch provides these helpers with CMake 3.16 or newer. Load ProtoLatch with
`find_package(ProtoLatch CONFIG REQUIRED)` or `add_subdirectory` to make both
helpers and `ProtoLatch::ProtoLatch` available. Create the executable or library
target before calling either helper. CMake must be able to add private
sources and link dependencies to that target.

## `protolatch_add_protobuf`

Call the helper from the `CMakeLists.txt` that defines the target so the
generated sources and build rules share its directory scope.

```cmake
protolatch_add_protobuf(target
    PROTOS files...
    [PROTO_ROOT directory]
    [IMPORT_DIRS directories...]
    [DEPENDS files...]
)
```

| Argument | Purpose |
| --- | --- |
| `target` | Existing target that compiles the generated C++ code. |
| `PROTOS` | Required list of `.proto` files to generate. Each file must be inside `PROTO_ROOT`. |
| `PROTO_ROOT` | Schema root and first `protoc` import directory. Defaults to `CMAKE_CURRENT_SOURCE_DIR`. |
| `IMPORT_DIRS` | Additional `protoc` import directories, searched after `PROTO_ROOT` in the order listed. |
| `DEPENDS` | Additional CMake build dependencies, such as imported schemas maintained outside `PROTOS`. |

Relative paths in `PROTOS`, `PROTO_ROOT`, and `IMPORT_DIRS` resolve against
`CMAKE_CURRENT_SOURCE_DIR` at the call site. `DEPENDS` entries pass directly
to CMake's custom command. Use an absolute path for an imported schema when
you need to identify its location explicitly.

The helper uses the `protobuf::protoc` executable target and the
`protobuf::libprotobuf` runtime target. If both are absent, it tries Protobuf
package config discovery. If either is still absent, it requires CMake's
`FindProtobuf` module to supply the missing targets. Set `CMAKE_PREFIX_PATH`
to the Protobuf install prefix when needed. Use a `protoc` that can run on
the build host and is compatible with the linked runtime.

During the build, one `protoc` command per call generates `.pb.cc` and `.pb.h`
files under `${CMAKE_CURRENT_BINARY_DIR}/protolatch/<target>`. Each output
preserves its schema's path relative to `PROTO_ROOT`. For example, with root
`proto`, `proto/sensors/reading.proto` produces `sensors/reading.pb.cc` and
`sensors/reading.pb.h` under that output directory.

The target receives the generated sources, their include directory, and links
to `ProtoLatch::ProtoLatch` and `protobuf::libprotobuf` privately. Use
`#include "sensors/reading.pb.h"` from code compiled in that target. The
generation rule reruns when a listed schema, a supplied `DEPENDS` file, or
the `protoc` executable changes.

`IMPORT_DIRS` makes schemas available for import resolution. Put every schema
that needs C++ generation in `PROTOS` and use `DEPENDS` to track additional
imported files. Keep the generated paths unique across calls sharing an output
directory. For example, generating `reading.proto` from two different roots
into the same target and build directory would declare the same output paths.

## `protolatch_add_codecs`

```cmake
protolatch_add_codecs(target SOURCES files...)
```

The required `SOURCES` list contains the application's C++ implementations
of its codec specializations. The helper adds those files as private target
sources and links `ProtoLatch::ProtoLatch` privately. Declare each explicit
specialization in a header visible where the corresponding conversion is used.

## Example

Given `src/main.cpp`, `src/reading_codec.cpp`, and a `proto` directory whose
`application_message.proto` imports `sensors/reading.proto`, configure the
application as follows.

```cmake
cmake_minimum_required(VERSION 3.16)
project(ReadingApp LANGUAGES CXX)

find_package(ProtoLatch CONFIG REQUIRED)
add_executable(reading_app src/main.cpp)

protolatch_add_protobuf(reading_app
    PROTO_ROOT proto
    PROTOS proto/sensors/reading.proto proto/application_message.proto
)
protolatch_add_codecs(reading_app SOURCES src/reading_codec.cpp)
```
