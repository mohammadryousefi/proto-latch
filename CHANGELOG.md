# Changelog

## 0.1.3

### Added
- Multi-language Protobuf generation for C++ and Python through `protolatch_add_protobuf()`.
- Language selection using `LANGUAGES CXX PYTHON`, defaulting to `CXX`.
- Generated artifact versioning using `VERSION`, defaulting to `0.0.0`.
- Optional Python wheel packaging using `PYTHON_WHEEL`, with automatically generated package metadata.
- Independent build targets for Python message generation and wheel packaging.
- Optional Python-specific Protobuf compiler selection.
- Incremental Python message generation.

### Compatibility
- Preserved backward compatibility with existing C++-only build configurations.
- Generated artifacts are versioned independently of ProtoLatch.
- No changes to the C++ or Python codec and envelope binding APIs.

## 0.1.2

- Add `to_envelope` and `from_envelope` in C++ and Python to select a Protobuf `oneof` arm explicitly. Multiple arms can reuse the same application type, wire message type, and payload codecs.
- Keep automatic envelope bindings for default arms. The `ReadingChannels` example verifies that `live` and `last` retain their channel on the wire and decode to the same `Reading` type.
- Include the MIT license in the C++ archive and the Python distributions.

## 0.1.1

- Support CMake 3.16 and newer for standalone, vendored, and installed C++ builds.
- Support full Protobuf 3.6 messages in the C++ `oneof` envelope helper.
- Rename the public C++ API, CMake package, and Python package to ProtoLatch.
- Expose Protobuf generation through `protolatch_add_protobuf`.
- Document toolchain requirements and command-line build and test workflows.

## 0.1.0

- Header-only C++17 codecs for directional conversion between application and message types. The default codec constructs the output from the input, and applications can supply explicit specializations.
- C++ `EnvelopeBinding` connects an application type to a generated Protobuf `oneof` field and reuses the payload codecs in both directions.
- Python 3.7+ companion with exact-type codec lookup, function and class decorators, paired registration, reusable envelope bindings, and bundled type hints.
- Relocatable CMake package with an exported target and helpers for generated Protobuf sources and application codecs.
- C++ and Python examples share one Protobuf schema. The example applications handle serialization, parsing, and delivery.
