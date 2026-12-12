"""Directional conversions between application and wire types."""

from typing import Callable, Dict, Tuple, Type, TypeVar, cast

_Source = TypeVar("_Source")
_Target = TypeVar("_Target")


class Codec:
    """Keep the conversions for an application in one registry."""

    def __init__(self) -> None:
        self._converters: Dict[Tuple[type, type], Callable[[object], object]] = {}

    def register(
        self, source_type: Type[_Source], target_type: Type[_Target]
    ) -> Callable[[Callable[[_Source], _Target]], Callable[[_Source], _Target]]:
        """Register a function for one exact source and target type pair."""

        def decorate(converter: Callable[[_Source], _Target]) -> Callable[[_Source], _Target]:
            key = (source_type, target_type)
            if key in self._converters:
                raise ValueError(f"Codec already registered for {source_type!r} -> {target_type!r}")
            self._converters[key] = cast(Callable[[object], object], converter)
            return converter

        return decorate

    def convert(self, value: object, target_type: Type[_Target]) -> _Target:
        """Convert a value with its registered mapping or pass an exact match through."""
        source_type = type(value)
        converter = self._converters.get((source_type, target_type))
        if converter is not None:
            return cast(_Target, converter(value))
        if source_type is target_type:
            return cast(_Target, value)
        raise TypeError(f"No codec registered for {source_type!r} -> {target_type!r}")
