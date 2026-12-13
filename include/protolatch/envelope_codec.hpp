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
            using Wire = typename ToEnvelope::WireMessage;
            const auto* field = envelopeField<Output, ToEnvelope>();
            Output envelope;
            auto* payload = envelope.GetReflection()->MutableMessage(&envelope, field);
            payload->CopyFrom(convert<Input, Wire>(std::forward<Value>(value)));
            return envelope;
        } else {
            using Wire = typename FromEnvelope::WireMessage;
            const auto* field = envelopeField<Input, FromEnvelope>();
            const auto* reflection = value.GetReflection();
            if (!reflection->HasField(value, field)) {
                throw std::invalid_argument("Expected envelope payload " + field->full_name());
            }
            const auto& payload = reflection->GetMessage(value, field);
            const auto* wire = generatedPayload<Wire>(payload);
            if (wire == nullptr) {
                throw std::invalid_argument("Unexpected wire message type for " + field->full_name());
            }
            return convert<Wire, Output>(*wire);
        }
    }
};

} // namespace detail
} // namespace protolatch

#endif
