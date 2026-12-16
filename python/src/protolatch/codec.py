"""Directional conversions between application and wire types."""

from typing import Callable, Optional, Type, TypeVar, Union, cast, overload

from . import _registration

_Source = TypeVar("_Source")
_Target = TypeVar("_Target")
_Definition = TypeVar("_Definition")


class Codec:
    """Store directional converters in an application-local registry.

    Converters are keyed by exact source and destination classes. Each Codec
    instance has its own mappings and can bind them to Protobuf oneof fields.
    """

    def __init__(self) -> None:
        self._converters: _registration.Converters = {}

    def register(
        self, source_type: Type[_Source], target_type: Type[_Target]
    ) -> Callable[[Callable[[_Source], _Target]], Callable[[_Source], _Target]]:
        """Create a decorator for one direction of a conversion.

        Parameters
        ----------
        source_type
            Exact class of the value the converter accepts.
        target_type
            Destination class the converter returns.

        The decorator installs the mapping and returns the original function.
        Applying it to an already registered pair raises ValueError.
        """

        return _registration.converter_decorator(
            source_type, target_type, self._install_converters
        )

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
        """Register two payload conversions with an optional envelope binding.

        Parameters
        ----------
        domain_type, wire_type
            Distinct application and wire classes for the conversion pair.
        to_wire, from_wire
            Callables for the application-to-wire and wire-to-application
            directions. Omit both to use the class decorator form.
        envelope, field
            Optional Protobuf envelope class and its message-valued oneof
            field name. Supply them together to register both envelope
            directions alongside the payload pair.

        With both callables supplied, install the mappings and return None.
        With both omitted, return a decorator that registers a class's static
        ``to_wire`` and ``from_wire`` methods and returns the original class.

        Registration raises TypeError if either converter is missing or
        non-callable. Identical payload classes, invalid envelope settings,
        and duplicate mappings raise ValueError. Each installation checks all
        its mappings before updating the registry.
        """
        install = _registration.pair_installer(
            domain_type, wire_type, envelope, field, self.convert, self._install_converters
        )

        if to_wire is None and from_wire is None:
            return _registration.pair_decorator(install)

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
        """Bind both envelope directions to one Protobuf oneof field.

        Parameters
        ----------
        domain_type
            Application class to convert to and from the envelope.
        wire_type
            Generated Protobuf class of the enclosed message.
        envelope_type
            Generated Protobuf class that owns the field.
        field
            Name of the message-valued oneof field whose type is wire_type.

        Install both directions and return None. Each direction uses convert
        for the inner payload conversion. Reading an envelope checks that the
        bound oneof field is active.

        An invalid field or envelope type, or a duplicate mapping, raises
        ValueError before either direction is added to the registry.
        """
        converters = _registration.envelope_converters(
            domain_type, wire_type, envelope_type, field, self.convert
        )
        self._install_converters(converters)

    def to_envelope(self, value: object, envelope_type: Type[_Target], *, field: str) -> _Target:
        """Convert a value into a named message field in an envelope's oneof.

        Use the converter registered for the value's class and the generated
        field's message class. Return a new envelope with the selected field
        active. An invalid field raises ValueError. A missing payload converter
        raises TypeError.
        """
        _registration.envelope_field(type(value), envelope_type, field)
        envelope = envelope_type()
        _registration.set_envelope_payload(envelope, field, value, self.convert)
        return envelope

    def from_envelope(self, envelope: object, target_type: Type[_Target], *, field: str) -> _Target:
        """Convert the selected oneof field into a value of target_type.

        Use the converter registered for the field's message class and
        target_type. An invalid, inactive, or unset field raises ValueError.
        A missing payload converter raises TypeError.
        """
        wire_field = _registration.envelope_field(target_type, type(envelope), field)
        payload = _registration.active_envelope_payload(
            envelope, wire_field.containing_oneof.name, field
        )
        return self.convert(payload, target_type)

    def _install_converters(self, converters: _registration.Converters) -> None:
        for source_type, target_type in converters:
            if (source_type, target_type) in self._converters:
                raise ValueError(f"Codec already registered for {source_type!r} -> {target_type!r}")
        self._converters.update(converters)

    def convert(self, value: object, target_type: Type[_Target]) -> _Target:
        """Convert a value using its exact source class and the target class.

        Parameters
        ----------
        value
            Object to convert. Its source class is determined by type(value).
        target_type
            Class to look up as the destination of the conversion.

        Return the registered converter's result. If the types are identical
        and the pair has no converter, return value itself.

        An unregistered pair of distinct types raises TypeError. Envelope
        conversions raise ValueError if the bound oneof field is unset or a
        different field is active. Exceptions from converters propagate.
        """
        source_type = type(value)
        converter = self._converters.get((source_type, target_type))
        if converter is not None:
            return cast(_Target, converter(value))
        if source_type is target_type:
            return cast(_Target, value)
        raise TypeError(f"No codec registered for {source_type!r} -> {target_type!r}")
