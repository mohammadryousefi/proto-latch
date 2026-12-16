/**
 * @file
 * @brief Bind application objects to generated Protobuf oneof fields.
 */

#ifndef PROTOLATCH_ENVELOPE_CODEC_HPP
#define PROTOLATCH_ENVELOPE_CODEC_HPP

#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>

#include "codec.hpp"

namespace protolatch {

/**
 * @brief Name the payload type and field number for an envelope binding.
 * @tparam Wire Generated message type of the selected oneof field.
 * @tparam Number Protobuf field number, such as the generated constant
 *     @c ApplicationMessage::kReadingFieldNumber.
 */
template <typename Wire, int Number>
struct EnvelopeField {
    /// Generated message type stored in the bound field.
    using WireMessage = Wire;
    /// Protobuf field number used to find the bound field.
    static constexpr int fieldNumber = Number;
};

/**
 * @brief Bind both conversion directions for an object and a generated envelope.
 *
 * Specialize this template with an @c EnvelopeField base before converting the
 * pair. The binding reuses the codecs between @c Object and the payload type.
 * Encoding selects the bound oneof field. Decoding requires that field to be
 * active. An invalid field binding or a missing or different arm raises
 * @c std::invalid_argument during conversion.
 *
 * The envelope and payload must be distinct generated message types that
 * support the full Protobuf descriptor and reflection APIs.
 *
 * @tparam Object Application type converted to and from the payload.
 * @tparam Envelope Generated Protobuf message that owns the oneof field.
 */
template <typename Object, typename Envelope>
struct EnvelopeBinding {};

namespace detail {

template <typename Binding, typename = void>
inline constexpr bool hasEnvelopeBinding = false;

template <typename Binding>
inline constexpr bool hasEnvelopeBinding<Binding,
    std::void_t<typename Binding::WireMessage, decltype(Binding::fieldNumber)>> = true;

template <typename Envelope, typename Binding>
const google::protobuf::FieldDescriptor* envelopeField() {
    using Wire = typename Binding::WireMessage;
    static_assert(!std::is_same_v<Envelope, Wire>, "The envelope and wire message must differ");
    static_assert(std::is_base_of_v<google::protobuf::Message, Envelope> &&
                  std::is_base_of_v<google::protobuf::Message, Wire>,
                  "Envelope bindings require full Protobuf message types");

    static const auto* field = [] {
        const auto* candidate = Envelope::descriptor()->FindFieldByNumber(Binding::fieldNumber);
        if (candidate == nullptr || candidate->containing_oneof() == nullptr ||
            candidate->message_type() != Wire::descriptor()) {
            throw std::invalid_argument("Envelope field number " +
                std::to_string(Binding::fieldNumber) + " must be a oneof field of the bound wire type");
        }
        return candidate;
    }();
    return field;
}

template <typename Wire>
const Wire* generatedPayload(const google::protobuf::Message& payload) {
#if defined(GOOGLE_PROTOBUF_VERSION) && GOOGLE_PROTOBUF_VERSION < 3008000
    // A generated type and a dynamic message may share a descriptor, but
    // each has its own reflection object.
    if (payload.GetReflection() != Wire::default_instance().GetReflection()) {
        return nullptr;
    }
    return static_cast<const Wire*>(&payload);
#else
    return google::protobuf::DynamicCastToGenerated<Wire>(&payload);
#endif
}

template <typename Object, typename Envelope, typename Binding, typename Value>
Envelope encodeEnvelope(Value&& value) {
    using Wire = typename Binding::WireMessage;
    const auto* field = envelopeField<Envelope, Binding>();
    Envelope envelope;
    auto* payload = envelope.GetReflection()->MutableMessage(&envelope, field);
    payload->CopyFrom(convert<Object, Wire>(std::forward<Value>(value)));
    return envelope;
}

template <typename Object, typename Binding, typename Envelope>
Object decodeEnvelope(const Envelope& envelope) {
    using Wire = typename Binding::WireMessage;
    const auto* field = envelopeField<Envelope, Binding>();
    const auto* reflection = envelope.GetReflection();
    if (!reflection->HasField(envelope, field)) {
        throw std::invalid_argument("Expected envelope payload " + field->full_name());
    }
    const auto& payload = reflection->GetMessage(envelope, field);
    const auto* wire = generatedPayload<Wire>(payload);
    if (wire == nullptr) {
        throw std::invalid_argument("Unexpected wire message type for " + field->full_name());
    }
    return convert<Wire, Object>(*wire);
}

template <typename Input, typename Output>
struct DefaultCodec<Input, Output,
    std::enable_if_t<hasEnvelopeBinding<EnvelopeBinding<Input, Output>> ||
                     hasEnvelopeBinding<EnvelopeBinding<Output, Input>>>> : std::true_type {
    using ToEnvelope = EnvelopeBinding<Input, Output>;
    using FromEnvelope = EnvelopeBinding<Output, Input>;

    template <typename Value>
    static Output process(Value&& value) {
        static_assert(!(hasEnvelopeBinding<ToEnvelope> && hasEnvelopeBinding<FromEnvelope>),
                      "Ambiguous envelope binding. Define an explicit Codec for this type pair.");

        if constexpr (hasEnvelopeBinding<ToEnvelope>) {
            return encodeEnvelope<Input, Output, ToEnvelope>(std::forward<Value>(value));
        } else {
            return decodeEnvelope<Output, FromEnvelope, Input>(value);
        }
    }
};

} // namespace detail

/**
 * @brief Convert an application object into an explicitly selected envelope field.
 * @tparam Envelope Generated Protobuf message containing the oneof field.
 * @tparam Wire Generated type of the message stored in the selected field.
 * @tparam FieldNumber Protobuf field number, usually a generated field constant.
 * @tparam Value Deduced application object or shared pointer type.
 * @param value Application payload to convert using its codec for @c Wire.
 * @return Envelope with the selected oneof field active.
 * @throws std::invalid_argument If the field is invalid or the input pointer is null.
 */
template <typename Envelope, typename Wire, int FieldNumber, typename Value>
Envelope to_envelope(Value&& value) {
    using Object = std::decay_t<decltype(detail::inputValue(std::forward<Value>(value)))>;
    using Binding = EnvelopeField<Wire, FieldNumber>;
    return detail::encodeEnvelope<Object, Envelope, Binding>(std::forward<Value>(value));
}

/**
 * @brief Convert an explicitly selected envelope field into an application object.
 * @tparam Object Destination application type.
 * @tparam Wire Generated type of the message stored in the selected field.
 * @tparam FieldNumber Protobuf field number, usually a generated field constant.
 * @tparam Value Deduced generated envelope or shared pointer type.
 * @param envelope Envelope whose selected oneof field is converted by the payload codec.
 * @return Application object corresponding to the payload.
 * @throws std::invalid_argument If the field is invalid, inactive, or the input pointer is null.
 */
template <typename Object, typename Wire, int FieldNumber, typename Value>
Object from_envelope(Value&& envelope) {
    using Binding = EnvelopeField<Wire, FieldNumber>;
    return detail::decodeEnvelope<Object, Binding>(detail::inputValue(std::forward<Value>(envelope)));
}

} // namespace protolatch

#endif
