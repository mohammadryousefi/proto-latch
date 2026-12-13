# WireFlow for Python

WireFlow maps application objects to wire message objects and back. A `Codec`
holds the conversions for one application. Your application supplies its
Protobuf schemas, serializes the generated messages, and handles delivery.

WireFlow supports Python 3.7 and newer. The registry uses the standard library.
Install Protobuf in applications that use generated Protobuf messages.

## Install

Install the 0.1.0 `wireflow-protobuf` wheel from the directory where you saved
it. The Python import is `wireflow`.

```sh
python -m pip install ./wireflow_protobuf-0.1.0-py3-none-any.whl
```

From the WireFlow source checkout, use `python -m pip install ./python`.

## Quickstart

This example uses two Python dataclasses so you can try both conversions in a
fresh environment.

```python
from dataclasses import dataclass

from wireflow import Codec


@dataclass
class Reading:
    sensor_id: int


@dataclass
class WireReading:
    sensor: int


codec = Codec()


@codec.register_pair(Reading, WireReading)
class ReadingCodec:
    @staticmethod
    def to_wire(reading: Reading) -> WireReading:
        return WireReading(sensor=reading.sensor_id)

    @staticmethod
    def from_wire(message: WireReading) -> Reading:
        return Reading(sensor_id=message.sensor)


wire_message = codec.convert(Reading(sensor_id=731), WireReading)
assert codec.convert(wire_message, Reading) == Reading(sensor_id=731)
```

Use `register(Source, Target)` for a single direction. With generated Protobuf
classes, `register_pair` also accepts `envelope=ApplicationMessage` and
`field="reading"` to bind both directions through a `oneof` field. Use
`register_envelope` to attach an existing payload pair to another envelope.

Run `python -m pydoc wireflow.Codec` to read the installed API reference.
