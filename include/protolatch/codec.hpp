/**
 * @file
 * @brief Directional codecs for application and wire values.
 */

#ifndef PROTOLATCH_CODEC_HPP
#define PROTOLATCH_CODEC_HPP

#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace protolatch::detail {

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

} // namespace protolatch::detail

/**
 * @brief Convert values for a source and destination type pair.
 *
 * The default codec constructs @c Output from the input. A matching envelope
 * binding supplies the default for envelope conversions. To define a custom
 * mapping, specialize the global @c Codec at namespace scope with a static
 * @c process function and declare the specialization before using the pair.
 *
 * @tparam Input Source type used to select the codec.
 * @tparam Output Type returned by the conversion.
 */
template <typename Input, typename Output>
class Codec {
    using Value = std::remove_cv_t<std::remove_reference_t<Input>>;
    using Default = protolatch::detail::DefaultCodec<Input, Output>;

    template <typename Argument>
    static Output processDefault(Argument&& input) {
        if constexpr (Default::value) {
            return Default::process(std::forward<Argument>(input));
        } else {
            return Output(std::forward<Argument>(input));
        }
    }

public:
    /// Convert a mutable lvalue.
    static Output process(Value& input) {
        return processDefault(input);
    }

    /// Convert a const lvalue.
    static Output process(const Value& input) {
        return processDefault(input);
    }

    /// Convert an rvalue, moving from it when the output constructor does so.
    static Output process(Value&& input) {
        return processDefault(std::move(input));
    }

    /**
     * @brief Convert a shared pointer's pointee as a const reference.
     * @tparam Pointee Type stored in the shared pointer.
     * @param input Shared pointer to the source object.
     * @return The converted value.
     * @throws std::invalid_argument If @p input is null.
     */
    template <typename Pointee>
    static Output process(const std::shared_ptr<Pointee>& input) {
        return process(protolatch::detail::inputValue(input));
    }
};

/// Public codec and envelope conversion APIs.
namespace protolatch {

using ::Codec;

/**
 * @brief Convert a value using the codec for the requested type pair.
 *
 * A direct argument keeps its value category. For a @c std::shared_ptr,
 * the codec receives a const reference to the pointee for the call.
 *
 * @tparam Input Source type used to select the codec.
 * @tparam Output Type returned by the conversion.
 * @tparam Value Deduced type of the supplied argument.
 * @param value Input object or shared pointer to the input object.
 * @return The result of @c Codec<Input,Output>::process.
 * @throws std::invalid_argument If @p value is a null shared pointer. The
 * envelope codec also throws for an invalid binding or an unexpected arm.
 */
template <typename Input, typename Output, typename Value>
Output convert(Value&& value) {
    return Codec<Input, Output>::process(detail::inputValue(std::forward<Value>(value)));
}

} // namespace protolatch

#endif
