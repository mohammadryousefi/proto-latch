from dataclasses import dataclass
import unittest

from application_messages.example_project.application_message_pb2 import (
    ApplicationMessage,
    ReadingChannels,
)
from example_project.diagnostics.health.status_pb2 import Status as WireStatus
from example_project.telemetry.sensors.reading_pb2 import Reading as WireReading
from google.protobuf import descriptor_pb2, descriptor_pool, message, reflection, struct_pb2
from protolatch import Codec


@dataclass(frozen=True)
class Reading:
    value: int


def encode_reading(reading):
    return WireReading(value=reading.value + 1)


def decode_reading(wire):
    return Reading(wire.value - 1)


def alternate_envelope_type():
    reading = WireReading.DESCRIPTOR
    schema = descriptor_pb2.FileDescriptorProto(
        name="protolatch_tests/alternate_envelope.proto",
        package="protolatch_tests",
        syntax="proto3",
        dependency=[reading.file.name],
    )
    envelope = schema.message_type.add(name="AlternateEnvelope")
    envelope.oneof_decl.add(name="payload")
    envelope.field.add(
        name="archived_reading",
        number=1,
        label=descriptor_pb2.FieldDescriptorProto.LABEL_OPTIONAL,
        type=descriptor_pb2.FieldDescriptorProto.TYPE_MESSAGE,
        type_name=f".{reading.full_name}",
        oneof_index=0,
    )
    file_descriptor = descriptor_pool.Default().AddSerializedFile(schema.SerializeToString())
    descriptor = file_descriptor.message_types_by_name[envelope.name]
    return reflection.GeneratedProtocolMessageType(
        envelope.name, (message.Message,), {"DESCRIPTOR": descriptor}
    )


class EnvelopeCodecTests(unittest.TestCase):
    def setUp(self):
        self.codec = Codec()
        self.codec.register(Reading, WireReading)(encode_reading)
        self.codec.register(WireReading, Reading)(decode_reading)

    def test_decodes_and_encodes_using_the_payload_codecs(self):
        self.codec.register_envelope(Reading, WireReading, ApplicationMessage, field="reading")

        envelope = self.codec.convert(Reading(17), ApplicationMessage)
        self.assertEqual(envelope.WhichOneof("payload"), "reading")
        self.assertEqual(envelope.reading.value, 18)
        self.assertEqual(self.codec.convert(envelope, Reading), Reading(17))

    def test_selects_the_field_even_when_the_payload_has_default_values(self):
        self.codec.register_envelope(Reading, WireReading, ApplicationMessage, field="reading")

        envelope = self.codec.convert(Reading(-1), ApplicationMessage)
        parsed = ApplicationMessage.FromString(envelope.SerializeToString())
        self.assertEqual(parsed.WhichOneof("payload"), "reading")
        self.assertEqual(parsed.reading, WireReading())
        self.assertEqual(self.codec.convert(parsed, Reading), Reading(-1))

    def test_rejects_an_unset_or_different_payload(self):
        self.codec.register_envelope(Reading, WireReading, ApplicationMessage, field="reading")

        status_message = ApplicationMessage(status=WireStatus(healthy=True))
        for envelope in (ApplicationMessage(), status_message):
            with self.subTest(field=envelope.WhichOneof("payload")):
                with self.assertRaises(ValueError):
                    self.codec.convert(envelope, Reading)

    def test_rejects_unknown_and_mismatched_fields(self):
        for field, wire_type in (("missing", WireReading), ("reading", WireStatus)):
            with self.subTest(field=field, wire_type=wire_type):
                with self.assertRaises(ValueError):
                    self.codec.register_envelope(Reading, wire_type, ApplicationMessage, field=field)

        self.codec.register_envelope(Reading, WireReading, ApplicationMessage, field="reading")

    def test_duplicate_reverse_converter_leaves_forward_converter_unregistered(self):
        self.codec.register(ApplicationMessage, Reading)(lambda envelope: Reading(99))

        with self.assertRaises(ValueError):
            self.codec.register_envelope(Reading, WireReading, ApplicationMessage, field="reading")

        self.assertEqual(self.codec.convert(ApplicationMessage(), Reading), Reading(99))
        with self.assertRaises(TypeError):
            self.codec.convert(Reading(17), ApplicationMessage)


class PairedEnvelopeCodecTests(unittest.TestCase):
    def test_reuses_a_full_registration_with_another_envelope(self):
        codec = Codec()
        codec.register_pair(
            Reading, WireReading, encode_reading, decode_reading, ApplicationMessage, "reading"
        )
        alternate = alternate_envelope_type()
        codec.register_envelope(Reading, WireReading, alternate, field="archived_reading")

        reading = Reading(17)
        self.assertEqual(codec.convert(reading, WireReading).value, 18)
        self.assertEqual(codec.convert(WireReading(value=18), Reading), reading)
        for envelope_type, field in ((ApplicationMessage, "reading"), (alternate, "archived_reading")):
            with self.subTest(field=field):
                envelope = codec.convert(reading, envelope_type)
                self.assertEqual(envelope.WhichOneof("payload"), field)
                self.assertEqual(getattr(envelope, field).value, 18)
                self.assertEqual(codec.convert(envelope, Reading), reading)

    def test_decorator_registers_both_envelope_directions(self):
        codec = Codec()

        @codec.register_pair(Reading, WireReading, envelope=ApplicationMessage, field="reading")
        class ReadingCodec:
            to_wire = staticmethod(encode_reading)
            from_wire = staticmethod(decode_reading)

        envelope = codec.convert(Reading(17), ApplicationMessage)
        self.assertEqual(envelope.WhichOneof("payload"), "reading")
        self.assertEqual(envelope.reading, ReadingCodec.to_wire(Reading(17)))
        self.assertEqual(codec.convert(envelope, Reading), Reading(17))

    def test_invalid_envelope_leaves_payload_pair_unregistered(self):
        codec = Codec()

        with self.assertRaises(ValueError):
            codec.register_pair(
                Reading, WireReading, encode_reading, decode_reading,
                envelope=ApplicationMessage, field="status",
            )

        with self.assertRaises(TypeError):
            codec.convert(Reading(17), WireReading)
        with self.assertRaises(TypeError):
            codec.convert(WireReading(value=18), Reading)


class ExplicitEnvelopeCodecTests(unittest.TestCase):
    def setUp(self):
        self.codec = Codec()
        self.codec.register_pair(
            Reading, WireReading, encode_reading, decode_reading, ReadingChannels, "live"
        )

    def test_same_reading_type_round_trips_on_both_channels(self):
        reading = Reading(17)
        last = self.codec.to_envelope(reading, ReadingChannels, field="last")
        live = self.codec.convert(reading, ReadingChannels)

        live = ReadingChannels.FromString(live.SerializeToString())
        last = ReadingChannels.FromString(last.SerializeToString())
        self.assertEqual(live.WhichOneof("channel"), "live")
        self.assertEqual(last.WhichOneof("channel"), "last")
        self.assertEqual(live.live.value, 18)
        self.assertEqual(last.last.value, 18)
        self.assertEqual(self.codec.convert(live, Reading), reading)
        self.assertEqual(self.codec.from_envelope(last, Reading, field="last"), reading)

    def test_rejects_wrong_or_unset_channel(self):
        reading = Reading(17)
        live = self.codec.convert(reading, ReadingChannels)
        last = self.codec.to_envelope(reading, ReadingChannels, field="last")

        with self.assertRaises(ValueError):
            self.codec.convert(last, Reading)
        for envelope in (live, ReadingChannels()):
            with self.subTest(channel=envelope.WhichOneof("channel")):
                with self.assertRaises(ValueError):
                    self.codec.from_envelope(envelope, Reading, field="last")

    def test_rejects_invalid_envelope_fields(self):
        for envelope_type, field in (
            (ReadingChannels, "missing"),
            (ReadingChannels, "non_channel"),
            (struct_pb2.Value, "string_value"),
        ):
            with self.subTest(field=field):
                with self.assertRaises(ValueError):
                    self.codec.to_envelope(Reading(17), envelope_type, field=field)
                with self.assertRaises(ValueError):
                    self.codec.from_envelope(envelope_type(), Reading, field=field)
