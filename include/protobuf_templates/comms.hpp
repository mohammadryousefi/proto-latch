#ifndef CPP_PROTOBUF_TEMPLATES_COMMS_HPP
#define CPP_PROTOBUF_TEMPLATES_COMMS_HPP

#include <functional>
#include <utility>

#include "serialization.hpp"

namespace protobuf_templates {

// Comms provides id_from, id_to, and a bytes field named innerpayload.
template <typename Comms, typename From, typename To, typename Envelope>
Comms makeComms(From&& from, To&& to, const Envelope& envelope) {
    Comms comms;
    comms.set_id_from(std::forward<From>(from));
    comms.set_id_to(std::forward<To>(to));
    comms.set_innerpayload(serialize(envelope));
    return comms;
}

template <typename Envelope, typename Value>
Envelope unpackEnvelope(const Value& value) {
    return deserialize<Envelope>(detail::inputValue(value).innerpayload());
}

// The handler receives the borrowed outer message and an owned envelope
// rvalue. The caller chooses how to dispatch the envelope's active case.
template <typename Envelope, typename Handler>
auto makeCommsCallback(Handler&& handler) {
    return [handler = std::forward<Handler>(handler)](const auto& value) mutable {
        const auto& comms = detail::inputValue(value);
        std::invoke(handler, comms, unpackEnvelope<Envelope>(comms));
    };
}

} // namespace protobuf_templates

#endif
