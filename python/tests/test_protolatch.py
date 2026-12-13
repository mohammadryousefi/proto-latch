from dataclasses import dataclass
import unittest

from protolatch import Codec


@dataclass(frozen=True)
class Reading:
    value: int


@dataclass(frozen=True)
class WireReading:
    value: int


def to_wire(reading: Reading) -> WireReading:
    return WireReading(value=reading.value)


def from_wire(message: WireReading) -> Reading:
    return Reading(message.value)


class CodecTests(unittest.TestCase):
    def test_registers_each_direction(self):
        codec = Codec()
        self.assertIs(codec.register(Reading, WireReading)(to_wire), to_wire)
        reading = Reading(-17)
        message = codec.convert(reading, WireReading)
        self.assertEqual(message, WireReading(value=-17))

        with self.assertRaises(TypeError):
            codec.convert(message, Reading)

        codec.register(WireReading, Reading)(from_wire)
        self.assertEqual(codec.convert(message, Reading), reading)

    def test_register_pair_maps_both_directions(self):
        codec = Codec()
        codec.register_pair(Reading, WireReading, to_wire, from_wire)

        self.assertEqual(codec.convert(Reading(7), WireReading), WireReading(7))
        self.assertEqual(codec.convert(WireReading(-17), Reading), Reading(-17))

    def test_register_pair_decorator_registers_and_returns_class(self):
        codec = Codec()

        class ReadingCodec:
            to_wire = staticmethod(to_wire)
            from_wire = staticmethod(from_wire)

        decorate = codec.register_pair(Reading, WireReading)
        self.assertIs(decorate(ReadingCodec), ReadingCodec)
        self.assertEqual(codec.convert(Reading(7), WireReading), WireReading(7))
        self.assertEqual(codec.convert(WireReading(-17), Reading), Reading(-17))

    def test_register_pair_rejects_reverse_duplicate_without_installing_forward(self):
        codec = Codec()
        codec.register(WireReading, Reading)(from_wire)

        with self.assertRaises(ValueError):
            codec.register_pair(Reading, WireReading, to_wire, lambda message: Reading(0))

        self.assertEqual(codec.convert(WireReading(7), Reading), Reading(7))
        with self.assertRaises(TypeError):
            codec.convert(Reading(7), WireReading)

    def test_registrations_belong_to_their_codec(self):
        codec = Codec()
        codec.register(Reading, WireReading)(to_wire)

        with self.assertRaises(TypeError) as error:
            Codec().convert(Reading(7), WireReading)

        self.assertIn("Reading", str(error.exception))
        self.assertIn("WireReading", str(error.exception))

    def test_subclass_requires_its_own_mapping(self):
        class SensorReading(Reading):
            pass

        codec = Codec()
        codec.register(Reading, WireReading)(to_wire)

        with self.assertRaises(TypeError):
            codec.convert(SensorReading(7), WireReading)

    def test_rejects_duplicate_registration(self):
        codec = Codec()
        codec.register(Reading, WireReading)(to_wire)

        with self.assertRaises(ValueError):
            codec.register(Reading, WireReading)(lambda reading: WireReading(value=0))

        self.assertEqual(codec.convert(Reading(7), WireReading), WireReading(value=7))

    def test_identical_types_pass_through_without_a_mapping(self):
        message = WireReading(value=7)
        self.assertIs(Codec().convert(message, WireReading), message)
