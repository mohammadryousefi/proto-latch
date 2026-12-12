from dataclasses import dataclass
from typing import List, Union

from application_messages.example_project.application_message_pb2 import ApplicationMessage
from example_project.diagnostics.health.status_pb2 import Status as WireStatus
from example_project.telemetry.sensors.reading_pb2 import Reading as WireReading
from protobuf_templates import Codec, callback, send


@dataclass(frozen=True)
class Reading:
    sensor_id: int
    value: int


@dataclass(frozen=True)
class Status:
    healthy: bool


@dataclass(frozen=True)
class Envelope:
    payload: Union[Reading, Status]


codec = Codec()


@codec.register(Reading, WireReading)
def encode_reading(reading: Reading) -> WireReading:
    return WireReading(sensor_id=reading.sensor_id, value=reading.value)


@codec.register(WireReading, Reading)
def decode_reading(message: WireReading) -> Reading:
    return Reading(sensor_id=message.sensor_id, value=message.value)


@codec.register(Status, WireStatus)
def encode_status(status: Status) -> WireStatus:
    return WireStatus(healthy=status.healthy)


@codec.register(WireStatus, Status)
def decode_status(message: WireStatus) -> Status:
    return Status(healthy=message.healthy)


@codec.register(Envelope, ApplicationMessage)
def encode_envelope(envelope: Envelope) -> ApplicationMessage:
    message = ApplicationMessage()
    payload = envelope.payload
    if isinstance(payload, Reading):
        message.reading.CopyFrom(codec.convert(payload, WireReading))
    else:
        message.status.CopyFrom(codec.convert(payload, WireStatus))
    return message


@codec.register(ApplicationMessage, Envelope)
def decode_envelope(message: ApplicationMessage) -> Envelope:
    payload = message.WhichOneof("payload")
    if payload == "reading":
        return Envelope(codec.convert(message.reading, Reading))
    if payload == "status":
        return Envelope(codec.convert(message.status, Status))
    raise ValueError("ApplicationMessage requires a supported payload")


def print_payload(envelope: Envelope) -> None:
    payload = envelope.payload
    if isinstance(payload, Reading):
        print(f"Sensor {payload.sensor_id} reported {payload.value}")
    else:
        print(f"Diagnostics {'healthy' if payload.healthy else 'unhealthy'}")


def main() -> None:
    packets: List[bytes] = []
    receive = callback(ApplicationMessage, Envelope, print_payload, codec=codec)

    send(Envelope(Reading(731, -28)), ApplicationMessage, packets.append, codec=codec)
    send(Envelope(Status(True)), ApplicationMessage, packets.append, codec=codec)

    for packet in packets:
        receive(packet)


if __name__ == "__main__":
    main()
