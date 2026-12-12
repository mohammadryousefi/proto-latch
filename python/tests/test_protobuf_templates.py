from dataclasses import dataclass
import unittest

from google.protobuf.message import DecodeError
from google.protobuf.wrappers_pb2 import Int32Value

from protobuf_templates import Codec, callback, deserialize, send, serialize


@dataclass(frozen=True)
class Reading:
    value: int


def to_wire(reading: Reading) -> Int32Value:
    return Int32Value(value=reading.value)


def from_wire(message: Int32Value) -> Reading:
    return Reading(message.value)


class CodecTests(unittest.TestCase):
    def test_registers_each_direction(self):
        codec = Codec()
        self.assertIs(codec.register(Reading, Int32Value)(to_wire), to_wire)
        reading = Reading(-17)
        message = codec.convert(reading, Int32Value)
        self.assertEqual(message, Int32Value(value=-17))

        with self.assertRaises(TypeError):
            codec.convert(message, Reading)

        codec.register(Int32Value, Reading)(from_wire)
        self.assertEqual(codec.convert(message, Reading), reading)

    def test_registrations_belong_to_their_codec(self):
        codec = Codec()
        codec.register(Reading, Int32Value)(to_wire)

        with self.assertRaises(TypeError) as error:
            Codec().convert(Reading(7), Int32Value)

        self.assertIn("Reading", str(error.exception))
        self.assertIn("Int32Value", str(error.exception))

    def test_subclass_requires_its_own_mapping(self):
        class SensorReading(Reading):
            pass

        codec = Codec()
        codec.register(Reading, Int32Value)(to_wire)

        with self.assertRaises(TypeError):
            codec.convert(SensorReading(7), Int32Value)

    def test_rejects_duplicate_registration(self):
        codec = Codec()
        codec.register(Reading, Int32Value)(to_wire)

        with self.assertRaises(ValueError):
            codec.register(Reading, Int32Value)(lambda reading: Int32Value())

        self.assertEqual(codec.convert(Reading(7), Int32Value), Int32Value(value=7))

    def test_identical_types_pass_through_without_a_mapping(self):
        message = Int32Value(value=7)
        self.assertIs(Codec().convert(message, Int32Value), message)


class MessagingTests(unittest.TestCase):
    def setUp(self):
        self.codec = Codec()
        self.codec.register(Reading, Int32Value)(to_wire)
        self.codec.register(Int32Value, Reading)(from_wire)

    def test_serialization_uses_protobuf_wire_bytes(self):
        message = Int32Value(value=42)
        self.assertEqual(serialize(message), b"\x08\x2a")
        self.assertEqual(deserialize(Int32Value, b"\x08\x2a"), message)

    def test_send_and_callback_round_trip_a_dataclass(self):
        packets = []
        received = []
        send_result = object()
        callback_result = object()

        def transport(data: bytes):
            packets.append(data)
            return send_result

        def handler(reading: Reading):
            received.append(reading)
            return callback_result

        reading = Reading(-17)
        result = send(reading, Int32Value, transport, codec=self.codec)
        self.assertIs(result, send_result)
        self.assertEqual(packets, [Int32Value(value=-17).SerializeToString()])

        receive = callback(Int32Value, Reading, handler, codec=self.codec)
        self.assertIs(receive(packets[0]), callback_result)
        self.assertEqual(received, [reading])

    def test_invalid_bytes_skip_the_handler(self):
        received = []
        receive = callback(Int32Value, Reading, received.append, codec=self.codec)

        with self.assertRaises(DecodeError):
            receive(b"\x08")

        self.assertEqual(received, [])

    def test_callback_propagates_handler_errors(self):
        def handler(reading: Reading):
            raise RuntimeError(f"cannot process reading {reading.value}")

        receive = callback(Int32Value, Reading, handler, codec=self.codec)
        with self.assertRaisesRegex(RuntimeError, "cannot process reading 7"):
            receive(b"\x08\x07")
