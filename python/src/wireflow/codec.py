"""Directional conversions between application and wire types."""

from typing import Callable, Dict, Optional, Tuple, Type, TypeVar, Union, cast, overload

_Source = TypeVar("_Source")
_Target = TypeVar("_Target")
_Definition = TypeVar("_Definition")
_Converter = Callable[[object], object]
_Converters = Dict[Tuple[type, type], _Converter]


class Codec:
    """Keep the conversions for an application in one registry."""

    def __init__(self) -> None:
        self._converters: _Converters = {}

    def register(
        self, source_type: Type[_Source], target_type: Type[_Target]
    ) -> Callable[[Callable[[_Source], _Target]], Callable[[_Source], _Target]]:
        """Register a function for one exact source and target type pair."""

        def decorate(converter: Callable[[_Source], _Target]) -> Callable[[_Source], _Target]:
            self._install_converters({(source_type, target_type): cast(_Converter, converter)})
            return converter

        return decorate

    @overload
    def register_pair(
        self,
        domain_type: Type[_Source],
        wire_type: Type[_Target],
        to_wire: Callable[[_Source], _Target],
        from_wire: Callable[[_Target], _Source],
        envelope: Optional[Type[object]] = None,
        field: Optional[str] = None,
    ) -> None:
        ...

    @overload
    def register_pair(
        self,
        domain_type: Type[_Source],
        wire_type: Type[_Target],
        *,
        envelope: Optional[Type[object]] = None,
        field: Optional[str] = None,
    ) -> Callable[[Type[_Definition]], Type[_Definition]]:
        ...

    def register_pair(
        self,
        domain_type: Type[_Source],
        wire_type: Type[_Target],
        to_wire: Optional[Callable[[_Source], _Target]] = None,
        from_wire: Optional[Callable[[_Target], _Source]] = None,
        envelope: Optional[Type[object]] = None,
        field: Optional[str] = None,
    ) -> Union[None, Callable[[Type[_Definition]], Type[_Definition]]]:
        """Register a payload codec pair and optionally both envelope conversions.

        With no functions supplied, decorate a class that defines static
        ``to_wire`` and ``from_wire`` methods.
        """
        if domain_type is wire_type:
            raise ValueError("The domain and wire types must differ for a codec pair")
        if (envelope is None) != (field is None):
            raise ValueError("Specify both envelope and field for an envelope binding")

        def install(forward: object, reverse: object) -> None:
            if not callable(forward) or not callable(reverse):
                raise TypeError("A codec pair requires callable to_wire and from_wire conversions")
            converters: _Converters = {
                (domain_type, wire_type): cast(_Converter, forward),
                (wire_type, domain_type): cast(_Converter, reverse),
            }
            if envelope is not None and field is not None:
                converters.update(
                    self._envelope_converters(domain_type, wire_type, envelope, field)
                )
            self._install_converters(converters)

        if to_wire is None and from_wire is None:
            def decorate(definition: Type[_Definition]) -> Type[_Definition]:
                install(getattr(definition, "to_wire", None), getattr(definition, "from_wire", None))
                return definition

            return decorate

        install(to_wire, from_wire)
        return None

    def register_envelope(
        self,
        domain_type: Type[_Source],
        wire_type: Type[object],
        envelope_type: Type[_Target],
        *,
        field: str,
    ) -> None:
        """Register both directions through one Protobuf envelope field."""
        self._install_converters(
            self._envelope_converters(domain_type, wire_type, envelope_type, field)
        )

    def _envelope_converters(
        self,
        domain_type: Type[_Source],
        wire_type: Type[object],
        envelope_type: Type[_Target],
        field: str,
    ) -> _Converters:
        if envelope_type is domain_type or envelope_type is wire_type:
            raise ValueError("The envelope type must differ from the domain and wire types")

        field_name = f"{envelope_type.__name__}.{field}"
        descriptor = getattr(envelope_type, "DESCRIPTOR", None)
        fields = getattr(descriptor, "fields_by_name", {})
        wire_field = fields.get(field)
        if wire_field is None or wire_field.containing_oneof is None:
            raise ValueError(f"{field_name} must be a field in a Protobuf oneof")
        wire_descriptor = getattr(wire_type, "DESCRIPTOR", None)
        if wire_descriptor is None or wire_field.message_type is not wire_descriptor:
            raise ValueError(f"{field_name} must be a message field of type {wire_type.__name__}")

        oneof = wire_field.containing_oneof.name

        def to_envelope(value: _Source) -> _Target:
            envelope = envelope_type()
            getattr(envelope, field).CopyFrom(self.convert(value, wire_type))
            return envelope

        def from_envelope(envelope: _Target) -> _Source:
            active_field = getattr(envelope, "WhichOneof")(oneof)
            if active_field != field:
                raise ValueError(f"Expected {field_name}, got {active_field!r}")
            return self.convert(getattr(envelope, field), domain_type)

        return {
            (domain_type, envelope_type): cast(_Converter, to_envelope),
            (envelope_type, domain_type): cast(_Converter, from_envelope),
        }

    def _install_converters(self, converters: _Converters) -> None:
        for source_type, target_type in converters:
            if (source_type, target_type) in self._converters:
                raise ValueError(f"Codec already registered for {source_type!r} -> {target_type!r}")
        self._converters.update(converters)

    def convert(self, value: object, target_type: Type[_Target]) -> _Target:
        """Convert a value with its registered mapping or pass an exact match through."""
        source_type = type(value)
        converter = self._converters.get((source_type, target_type))
        if converter is not None:
            return cast(_Target, converter(value))
        if source_type is target_type:
            return cast(_Target, value)
        raise TypeError(f"No codec registered for {source_type!r} -> {target_type!r}")
