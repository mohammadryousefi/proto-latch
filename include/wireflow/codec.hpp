#ifndef WIREFLOW_CODEC_HPP
#define WIREFLOW_CODEC_HPP

#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace wireflow::detail {

template <typename T>
struct IsSharedPointer : std::false_type {};

template <typename T>
struct IsSharedPointer<std::shared_ptr<T>> : std::true_type {};

template <typename Value>
decltype(auto) inputValue(Value&& value) {
    if constexpr (IsSharedPointer<std::decay_t<Value>>::value) {
        if (!value) {
            throw std::invalid_argument("A protobuf input shared pointer must not be null");
        }
        return std::as_const(*value);
    } else {
        return std::forward<Value>(value);
    }
}

template <typename Input, typename Output, typename Enable = void>
struct DefaultCodec : std::false_type {};

} // namespace wireflow::detail

// Specialize Codec for domain conversions that require field mapping.
template <typename Input, typename Output>
class Codec {
    using Value = std::remove_cv_t<std::remove_reference_t<Input>>;
    using Default = wireflow::detail::DefaultCodec<Input, Output>;

    template <typename Argument>
    static Output processDefault(Argument&& input) {
        if constexpr (Default::value) {
            return Default::process(std::forward<Argument>(input));
        } else {
            return Output(std::forward<Argument>(input));
        }
    }

public:
    static Output process(Value& input) {
        return processDefault(input);
    }

    static Output process(const Value& input) {
        return processDefault(input);
    }

    static Output process(Value&& input) {
        return processDefault(std::move(input));
    }

    template <typename Pointee>
    static Output process(const std::shared_ptr<Pointee>& input) {
        return process(wireflow::detail::inputValue(input));
    }
};

namespace wireflow {

using ::Codec;

// Shared pointers borrow the pointee as const. A specialized codec receives
// the pointee, so its conversion methods can also serve ordinary inputs.
template <typename Input, typename Output, typename Value>
Output convert(Value&& value) {
    return Codec<Input, Output>::process(detail::inputValue(std::forward<Value>(value)));
}

} // namespace wireflow

#endif
