"""Build codec registrations and decorators for a registry."""

from typing import Any, Callable, Dict, Optional, Tuple, Type, TypeVar, cast

_Source = TypeVar("_Source")
_Target = TypeVar("_Target")
_Definition = TypeVar("_Definition")
_Converter = Callable[[object], object]
Converters = Dict[Tuple[type, type], _Converter]
_Convert = Callable[[object, type], object]
_Install = Callable[[Converters], None]
_InstallPair = Callable[[object, object], None]


def converter_decorator(
    source_type: Type[_Source], target_type: Type[_Target], install: _Install
) -> Callable[[Callable[[_Source], _Target]], Callable[[_Source], _Target]]:
    def decorate(converter: Callable[[_Source], _Target]) -> Callable[[_Source], _Target]:
        install({(source_type, target_type): cast(_Converter, converter)})
        return converter

    return decorate


def pair_decorator(install: _InstallPair) -> Callable[[Type[_Definition]], Type[_Definition]]:
    def decorate(definition: Type[_Definition]) -> Type[_Definition]:
        install(getattr(definition, "to_wire", None), getattr(definition, "from_wire", None))
        return definition

    return decorate


def pair_installer(
    domain_type: type,
    wire_type: type,
    envelope: Optional[type],
    field: Optional[str],
    convert: _Convert,
    install: _Install,
) -> _InstallPair:
    if domain_type is wire_type:
        raise ValueError("The domain and wire types must differ for a codec pair")
    if (envelope is None) != (field is None):
        raise ValueError("Specify both envelope and field for an envelope binding")

    def install_pair(to_wire: object, from_wire: object) -> None:
        if not callable(to_wire) or not callable(from_wire):
            raise TypeError("A codec pair requires callable to_wire and from_wire conversions")
        converters = {
            (domain_type, wire_type): cast(_Converter, to_wire),
            (wire_type, domain_type): cast(_Converter, from_wire),
        }
        if envelope is not None and field is not None:
            converters.update(
                envelope_converters(domain_type, wire_type, envelope, field, convert)
            )
        install(converters)

    return install_pair


def envelope_field(
    domain_type: type, envelope_type: type, field: str, wire_type: Optional[type] = None
) -> Any:
    if envelope_type is domain_type or envelope_type is wire_type:
        raise ValueError("The envelope type must differ from the domain and wire types")

    field_name = f"{envelope_type.__name__}.{field}"
    descriptor = getattr(envelope_type, "DESCRIPTOR", None)
    fields = getattr(descriptor, "fields_by_name", {})
    wire_field = fields.get(field)
    if wire_field is None or wire_field.containing_oneof is None:
        raise ValueError(f"{field_name} must be a field in a Protobuf oneof")
    if wire_type is not None:
        wire_descriptor = getattr(wire_type, "DESCRIPTOR", None)
        if wire_descriptor is None or wire_field.message_type is not wire_descriptor:
            raise ValueError(f"{field_name} must be a message field of type {wire_type.__name__}")
    elif wire_field.message_type is None:
        raise ValueError(f"{field_name} must be a message field")
    elif wire_field.message_type is descriptor:
        raise ValueError("The envelope type must differ from the domain and wire types")
    return wire_field


def set_envelope_payload(
    envelope: object, field: str, value: object, convert: _Convert, wire_type: Optional[type] = None
) -> None:
    payload = getattr(envelope, field)
    payload.CopyFrom(convert(value, type(payload) if wire_type is None else wire_type))


def active_envelope_payload(envelope: object, oneof: str, field: str) -> object:
    active_field = getattr(envelope, "WhichOneof")(oneof)
    if active_field != field:
        field_name = f"{type(envelope).__name__}.{field}"
        raise ValueError(f"Expected {field_name}, got {active_field!r}")
    return getattr(envelope, field)


def envelope_converters(
    domain_type: type, wire_type: type, envelope_type: type, field: str, convert: _Convert
) -> Converters:
    oneof = envelope_field(domain_type, envelope_type, field, wire_type).containing_oneof.name

    def to_envelope(value: object) -> object:
        envelope = envelope_type()
        set_envelope_payload(envelope, field, value, convert, wire_type)
        return envelope

    def from_envelope(envelope: object) -> object:
        return convert(active_envelope_payload(envelope, oneof, field), domain_type)

    return {(domain_type, envelope_type): to_envelope, (envelope_type, domain_type): from_envelope}
