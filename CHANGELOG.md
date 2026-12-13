# Changelog

## 0.1.0

- Header-only C++17 codecs for directional conversion between application and message types. The default codec constructs the output from the input, and applications can supply explicit specializations.
- C++ `EnvelopeBinding` connects an application type to a generated Protobuf `oneof` field and reuses the payload codecs in both directions.
- Python 3.7+ companion with exact-type codec lookup, function and class decorators, paired registration, and reusable envelope bindings. The distribution is `wireflow-protobuf` and exposes the `wireflow` import with bundled type hints.
- Relocatable CMake package with `WireFlow::WireFlow` and helpers for generated Protobuf sources and application codecs.
- C++ and Python examples share one Protobuf schema. The example applications handle serialization, parsing, and delivery.
