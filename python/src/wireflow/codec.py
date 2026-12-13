"""Directional conversions between application and wire types."""

from typing import Callable, Optional, Type, TypeVar, Union, cast, overload

from . import _registration

_Source = TypeVar("_Source")
_Target = TypeVar("_Target")
_Definition = TypeVar("_Definition")


class Codec:
    """Keep the conversions for an application in one registry."""

    def __init__(self) -> None:
        self._converters: _registration.Converters = {}

    def register(
        self, source_type: Type[_Source], target_type: Type[_Target]
    ) -> Callable[[Callable[[_Source], _Target]], Callable[[_Source], _Target]]:
        """Register a function for one exact source and target type pair."""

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
        """Register a payload codec pair and optionally both envelope conversions.

        With no functions supplied, decorate a class that defines static
        ``to_wire`` and ``from_wire`` methods.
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
        """Register both directions through one Protobuf envelope field."""
        converters = _registration.envelope_converters(
            domain_type, wire_type, envelope_type, field, self.convert
        )
        self._install_converters(converters)

    def _install_converters(self, converters: _registration.Converters) -> None:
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
