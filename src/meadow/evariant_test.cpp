#include "meadow/evariant.h"

#include <gtest/gtest.h>

#include <optional>
#include <type_traits>
#include <variant>

namespace MyVariant
{
struct Choice1 {
};
struct Choice2 {
    int a;
};
struct Choice3 {
};
EVARIANT_DECLARE_E_V(Choice1, Choice2, Choice3)
} // namespace MyVariant

namespace WithBuiltin
{
// Built-in alternatives need an alias (see evariant.h).
using int_ = int;
struct Text {
    const char* s;
};
EVARIANT_DECLARE_E_V(int_, Text)
} // namespace WithBuiltin

static_assert(std::is_same_v<MyVariant::V, std::variant<MyVariant::Choice1, MyVariant::Choice2, MyVariant::Choice3>>);
static_assert(std::is_enum_v<MyVariant::E> && !std::is_convertible_v<MyVariant::E, int>);
static_assert(static_cast<int>(MyVariant::E::Choice1) == 0);
static_assert(static_cast<int>(MyVariant::E::Choice2) == 1);
static_assert(static_cast<int>(MyVariant::E::Choice3) == 2);
static_assert(std::is_same_v<WithBuiltin::V, std::variant<int, WithBuiltin::Text>>);

TEST(evariant, T1)
{
    MyVariant::V v = MyVariant::Choice2{3};

    optional<int> q;
    switch (enum_of(v)) {
    case MyVariant::E::Choice1:
        break;
    EVARIANT_CASE(v, MyVariant, Choice2, x) {
        q = x.a;
    } break;
    case MyVariant::E::Choice3:
        break;
    }
    ASSERT_EQ(q, 3);
}

TEST(evariant, T2)
{
    MyVariant::V v = MyVariant::Choice3{};

    optional<int> q;
    switch (enum_of(v)) {
    case MyVariant::E::Choice1:
        q = 0;
        break;
    EVARIANT_CASE(v, MyVariant, Choice2, x) {
        q = x.a;
    } break;
    case MyVariant::E::Choice3:
        q = 10;
        break;
    }
    ASSERT_EQ(q, 10);
}

TEST(evariant, enum_of_follows_index)
{
    MyVariant::V v;
    EXPECT_EQ(enum_of(v), MyVariant::E::Choice1);
    v = MyVariant::Choice2{1};
    EXPECT_EQ(enum_of(v), MyVariant::E::Choice2);
    v = MyVariant::Choice3{};
    EXPECT_EQ(enum_of(v), MyVariant::E::Choice3);
    v.emplace<MyVariant::Choice1>();
    EXPECT_EQ(enum_of(v), MyVariant::E::Choice1);
}

TEST(evariant, case_gives_mutable_reference)
{
    MyVariant::V v = MyVariant::Choice2{3};
    switch (enum_of(v)) {
    case MyVariant::E::Choice1:
    case MyVariant::E::Choice3:
        FAIL();
    EVARIANT_CASE(v, MyVariant, Choice2, x) {
        static_assert(std::is_same_v<decltype(x), MyVariant::Choice2&>);
        x.a = 7;
    } break;
    }
    EXPECT_EQ(std::get<MyVariant::Choice2>(v).a, 7);
}

TEST(evariant, case_on_const_variant)
{
    const MyVariant::V v = MyVariant::Choice2{5};
    std::optional<int> q;
    switch (enum_of(v)) {
    case MyVariant::E::Choice1:
    case MyVariant::E::Choice3:
        break;
    EVARIANT_CASE(v, MyVariant, Choice2, x) {
        static_assert(std::is_same_v<decltype(x), const MyVariant::Choice2&>);
        q = x.a;
    } break;
    }
    EXPECT_EQ(q, 5);
}

TEST(evariant, builtin_alternative)
{
    WithBuiltin::V v = 42;
    std::optional<int> q;
    switch (enum_of(v)) {
    EVARIANT_CASE(v, WithBuiltin, int_, i) {
        q = i;
    } break;
    case WithBuiltin::E::Text:
        break;
    }
    EXPECT_EQ(q, 42);

    v = WithBuiltin::Text{"hi"};
    EXPECT_EQ(enum_of(v), WithBuiltin::E::Text);
}
