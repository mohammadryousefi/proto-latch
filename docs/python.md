# Python guide

ProtoLatch exposes a `Codec` registry for converting between application types
and generated Protobuf messages. Keep a registry in your project and register
your mappings there. Other modules can import that instance and call `convert`
with the destination class they need.

## Install

Use Python 3.7 or newer. From the repository root, install `protolatch` and
run its registry tests.

```sh
python -m pip install ./python
python -m unittest discover -s python/tests -v
```

The [package quickstart](../python/README.md#quickstart) runs with plain Python
dataclasses. For the examples below, generate the Protobuf modules by following
the [demo setup](#run-the-protobuf-demo).

## Register a payload and envelope together

The bundled schemas generate `WireReading` and `ApplicationMessage`.
`ApplicationMessage` declares `reading` as a message-valued field in its
`payload` oneof. In your application's codec module, import the generated
classes and register both mappings.

```python
from dataclasses import dataclass

from application_messages.example_project.application_message_pb2 import (
    ApplicationMessage,
)
from example_project.telemetry.sensors.reading_pb2 import Reading as WireReading
from protolatch import Codec


@dataclass
class Reading:
    sensor_id: int
    value: int


codec = Codec()


@codec.register_pair(Reading, WireReading, envelope=ApplicationMessage, field="reading")
class ReadingCodec:
    @staticmethod
    def to_wire(reading: Reading) -> WireReading:
        return WireReading(sensor_id=reading.sensor_id, value=reading.value)

    @staticmethod
    def from_wire(message: WireReading) -> Reading:
        return Reading(sensor_id=message.sensor_id, value=message.value)


reading = Reading(sensor_id=731, value=-28)
payload = codec.convert(reading, WireReading)
envelope = codec.convert(reading, ApplicationMessage)
assert codec.convert(payload, Reading) == reading
assert codec.convert(envelope, Reading) == reading
```

The decorator registers the class's two static methods when Python imports
your module. The envelope binding uses those same payload conversions and
sets or checks the `reading` field.

## Choose how to register

- Use `@codec.register(Source, Target)` on a function for one direction. The
  decorator returns the original function.
- Use `codec.register_pair(Reading, WireReading, to_wire, from_wire)` when the
  two functions already exist. Supply `envelope` and `field` together to bind
  the envelope in the same call. The class decorator also accepts a payload
  pair on its own by omitting both arguments.
- Use `codec.register_envelope` to bind a payload pair that already has its
  directional codecs. For example, if your project also generates an
  `ArchiveMessage` whose `archived_reading` oneof field has type `WireReading`,
  add the binding below to the same registry.

  ```python
  codec.register_envelope(Reading, WireReading, ArchiveMessage, field="archived_reading")
  archived = codec.convert(reading, ArchiveMessage)
  assert codec.convert(archived, Reading) == reading
  ```

## Conversion behavior

`convert(value, Target)` looks up the exact pair `(type(value), Target)`. If
you registered that pair, ProtoLatch calls its converter. An unregistered
conversion to the object's own class returns that object. Other missing pairs
raise `TypeError`. Subclasses use their own type pairs.

Duplicate pairs and invalid envelope bindings raise `ValueError`. Grouped
registrations validate every pair before adding entries to the registry. On
conversion, an envelope with a different or unset `oneof` arm raises
`ValueError` for the requested payload type.

## Reuse a payload type across channels

The bundled `ReadingChannels` message uses the same `WireReading` class in
the `live` and `last` arms of its `channel` oneof. With the payload converters
already registered, bind `live` for ordinary `convert` calls and select `last`
by name when you need that channel.

```python
from application_messages.example_project.application_message_pb2 import ReadingChannels

codec.register_envelope(Reading, WireReading, ReadingChannels, field="live")

live = codec.convert(reading, ReadingChannels)
last = codec.to_envelope(reading, ReadingChannels, field="last")

live_reading = codec.convert(live, Reading)
last_reading = codec.from_envelope(last, Reading, field="last")
```

For an incoming message, use `WhichOneof("channel")` to choose the decode call.
Keep the arm name alongside the `Reading` if the caller needs to distinguish
the channels. The explicit helpers use the registered payload converters and
check that the requested field is active on decode.

## Serialize and receive in your application

Use the generated Protobuf methods to turn an envelope into bytes and parse
incoming bytes. Your application decides how to deliver the bytes and which
payload type to request. For a connection carrying several payload kinds,
inspect `WhichOneof("payload")` and choose the destination class before
calling `convert`.

```python
packet = envelope.SerializeToString()
received = ApplicationMessage.FromString(packet)
assert codec.convert(received, Reading) == reading
```

## Run the Protobuf demo

The [demo](../examples/protobuf_example/python/example.py) uses Python classes
generated from the same schemas as the C++ example and sends two payload types
over an in-memory loopback. Generate the Python modules with a `protoc`
compatible with your Python Protobuf runtime. The default backend in Protobuf
4.21 requires `protoc` 3.19 or newer. Run these commands from the repository
root.

### PowerShell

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

### POSIX shell

```sh
python -m pip install ./python 'protobuf>=4.21'
schema=examples/protobuf_example/proto
mkdir -p build-python
protoc "--proto_path=$schema" --python_out=build-python \
    "$schema/application_messages/example_project/application_message.proto" \
    "$schema/example_project/telemetry/sensors/reading.proto" \
    "$schema/example_project/diagnostics/health/status.proto"
PYTHONPATH="$PWD/build-python" python examples/protobuf_example/python/example.py
PYTHONPATH="$PWD/build-python" python -m unittest discover -s examples/protobuf_example/python -v
```

The demo prints `Sensor 731 reported -28` and `Diagnostics healthy`.

## Test a C++ and Python round trip

The test reads an envelope written by the C++ example, converts it to a
Python `Reading`, and sends an updated reading back to C++ as a new envelope.
Install the Python Protobuf runtime in the interpreter CMake will use. The
example's `protoc` must generate bindings compatible with that runtime.
Use `-DPython3_EXECUTABLE=/path/to/python` to select an interpreter explicitly.

Build the test and run it through CTest from the repository root.

```sh
cmake -S . -B build-example -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DPROTOLATCH_BUILD_EXAMPLE=ON -DPROTOLATCH_BUILD_CROSS_LANGUAGE_TEST=ON
cmake --build build-example --config Release
cmake -E chdir build-example ctest -C Release -R ProtobufInterop --output-on-failure
```

The build also generates the Python modules under
`build-example/examples/protobuf_example/python-protos`. To run the same
test directly with `unittest`, point `PROTOLATCH_CPP_EXCHANGE` to the built
`protolatch_example_wire_exchange` executable. With a multi-config generator,
the executable is in the `Release` subdirectory.

### PowerShell

```powershell
$example = 'build-example/examples/protobuf_example'
$env:PROTOLATCH_CPP_EXCHANGE = (Resolve-Path "$example/protolatch_example_wire_exchange.exe").Path
$env:PYTHONPATH = "$example/python-protos;python/src"
python -m unittest discover -s examples/protobuf_example/python -p test_wire_exchange.py -v
```

### POSIX shell

```sh
example=build-example/examples/protobuf_example
PROTOLATCH_CPP_EXCHANGE="$example/protolatch_example_wire_exchange" \
PYTHONPATH="$example/python-protos:python/src" \
python -m unittest discover -s examples/protobuf_example/python -p test_wire_exchange.py -v
```

Direct test discovery skips the round trip if `PROTOLATCH_CPP_EXCHANGE` is unset.
