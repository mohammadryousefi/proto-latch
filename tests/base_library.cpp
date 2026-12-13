#include <protolatch/codec.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>

namespace {

struct WireValue {
    std::string payload;
};

struct DomainValue {
    std::string text;
};

} // namespace

template <>
class Codec<DomainValue, WireValue> {
public:
    static WireValue process(const DomainValue& value) { return WireValue{value.text}; }
};

template <>
class Codec<WireValue, DomainValue> {
public:
    static DomainValue process(const WireValue& value) { return DomainValue{value.payload}; }
};

namespace {

using protolatch::convert;

enum class InputKind { MutableLvalue, ConstLvalue, Rvalue };

struct ConvertedValue {
    explicit ConvertedValue(int&) : kind(InputKind::MutableLvalue) {}
    explicit ConvertedValue(const int&) : kind(InputKind::ConstLvalue) {}
    explicit ConvertedValue(int&&) : kind(InputKind::Rvalue) {}

    InputKind kind;
};

TEST(CodecTest, PreservesInputValueCategories) {
    int mutableValue = 1;
    const int constValue = 2;
    EXPECT_EQ((convert<int, ConvertedValue>(mutableValue).kind), InputKind::MutableLvalue);
    EXPECT_EQ((convert<int, ConvertedValue>(constValue).kind), InputKind::ConstLvalue);
    EXPECT_EQ((convert<int, ConvertedValue>(3).kind), InputKind::Rvalue);
}

TEST(CodecTest, BorrowsSharedPointeeAsConst) {
    EXPECT_EQ((convert<int, ConvertedValue>(std::make_shared<int>(4)).kind), InputKind::ConstLvalue);
}

TEST(CodecTest, RejectsNullSharedPointer) {
    EXPECT_THROW((convert<int, ConvertedValue>(std::shared_ptr<int>{})), std::invalid_argument);
}

TEST(CodecTest, ConvertsDomainValueToWireValue) {
    const DomainValue value{"ready"};
    EXPECT_EQ((convert<DomainValue, WireValue>(value).payload), "ready");
}

TEST(CodecTest, ConvertsSharedWireValueToDomainValue) {
    const auto incoming = std::make_shared<const WireValue>(WireValue{"accepted"});
    EXPECT_EQ((convert<WireValue, DomainValue>(incoming).text), "accepted");
}

} // namespace
