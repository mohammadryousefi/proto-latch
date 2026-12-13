from dataclasses import dataclass
from typing import List, Union

from application_messages.example_project.application_message_pb2 import ApplicationMessage
from example_project.diagnostics.health.status_pb2 import Status as WireStatus
from example_project.telemetry.sensors.reading_pb2 import Reading as WireReading
from protolatch import Codec


@dataclass(frozen=True)
class Reading:
    sensor_id: int
    value: int


@dataclass(frozen=True)
class Status:
    healthy: bool


codec = Codec()


@codec.register_pair(Reading, WireReading)
class ReadingCodec:
    @staticmethod
    def to_wire(reading: Reading) -> WireReading:
        return WireReading(sensor_id=reading.sensor_id, value=reading.value)

    @staticmethod
    def from_wire(message: WireReading) -> Reading:
        return Reading(sensor_id=message.sensor_id, value=message.value)


@codec.register_pair(Status, WireStatus)
class StatusCodec:
    @staticmethod
    def to_wire(status: Status) -> WireStatus:
        return WireStatus(healthy=status.healthy)

    @staticmethod
    def from_wire(message: WireStatus) -> Status:
        return Status(healthy=message.healthy)


PAYLOAD_TYPES = {
    "reading": (Reading, WireReading),
    "status": (Status, WireStatus),
}
for field, (domain_type, wire_type) in PAYLOAD_TYPES.items():
    codec.register_envelope(domain_type, wire_type, ApplicationMessage, field=field)


def print_payload(payload: Union[Reading, Status]) -> None:
    if isinstance(payload, Reading):
        print(f"Sensor {payload.sensor_id} reported {payload.value}")
    else:
        print(f"Diagnostics {'healthy' if payload.healthy else 'unhealthy'}")


def main() -> None:
    packets: List[bytes] = []
    for payload in (Reading(731, -28), Status(True)):
        message = codec.convert(payload, ApplicationMessage)
        packets.append(message.SerializeToString())

    for packet in packets:
        message = ApplicationMessage.FromString(packet)
        field = message.WhichOneof("payload")
        if field is None or field not in PAYLOAD_TYPES:
            raise ValueError("ApplicationMessage requires a supported payload")
        domain_type, _ = PAYLOAD_TYPES[field]
        print_payload(codec.convert(message, domain_type))


if __name__ == "__main__":
    main()
