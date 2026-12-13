"""Send and receive serialized Protobuf messages on a byte transport."""

from typing import Callable, Type, TypeVar

from google.protobuf.message import Message

from .codec import Codec

_Message = TypeVar("_Message", bound=Message)
_Target = TypeVar("_Target")
_Result = TypeVar("_Result")


def serialize(message: Message) -> bytes:
    """Serialize a generated message to bytes."""
    return message.SerializeToString()


def deserialize(message_type: Type[_Message], data: bytes) -> _Message:
    """Parse a complete byte message into the requested generated type."""
    return message_type.FromString(data)


def send(
    value: object,
    message_type: Type[Message],
    send_bytes: Callable[[bytes], _Result],
    *,
    codec: Codec,
) -> _Result:
    """Convert and serialize a value, then return the transport's result."""
    message = codec.convert(value, message_type)
    return send_bytes(serialize(message))


def callback(
    message_type: Type[Message],
    target_type: Type[_Target],
    handler: Callable[[_Target], _Result],
    *,
    codec: Codec,
) -> Callable[[bytes], _Result]:
    """Create a byte callback that supplies the handler with a converted value."""

    def receive(data: bytes) -> _Result:
        message = deserialize(message_type, data)
        return handler(codec.convert(message, target_type))

    return receive
