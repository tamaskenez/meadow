#include "meadow/enum.h"

#include <gtest/gtest.h>

TEST(enum, T1)
{
    enum class E {
        a,
        b,
        c
    };
    {
        Flags<E> fs;
        ASSERT_FALSE(fs.any());
        ASSERT_FALSE(fs.all());
    }
    {
        Flags<E> fs(E::b);
        ASSERT_TRUE(fs.any());
        ASSERT_FALSE(fs.all());
        ASSERT_FALSE(fs & E::a);
        ASSERT_TRUE(fs & E::b);
        ASSERT_FALSE(fs & E::c);
    }
    {
        auto fs = E::b | E::c;
        ASSERT_FALSE(fs & E::a);
        ASSERT_TRUE(fs & E::b);
        ASSERT_TRUE(fs & E::c);
    }
}

namespace
{
enum class Color : uint8_t {
    red = 1,
    green = 2,
    blue = 5
};

enum class Signed : int8_t {
    neg = -2,
    zero = 0
};
} // namespace

TEST(enum, enum_cast_from_any_int)
{
    static_assert(std::is_same_v<decltype(enum_cast_from_any_int<Color>(1)), std::optional<Color>>);
    EXPECT_EQ(enum_cast_from_any_int<Color>(1), Color::red);
    EXPECT_EQ(enum_cast_from_any_int<Color>(5u), Color::blue);
    EXPECT_EQ(enum_cast_from_any_int<Color>(int64_t{2}), Color::green);
    // In range of the underlying type but not an enumerator.
    EXPECT_EQ(enum_cast_from_any_int<Color>(0), std::nullopt);
    EXPECT_EQ(enum_cast_from_any_int<Color>(3), std::nullopt);
    // Out of range of the underlying type: no wrap around to a valid enumerator (257 -> 1, -255 -> 1).
    EXPECT_EQ(enum_cast_from_any_int<Color>(257), std::nullopt);
    EXPECT_EQ(enum_cast_from_any_int<Color>(-255), std::nullopt);
    EXPECT_EQ(enum_cast_from_any_int<Color>(-1), std::nullopt);
    EXPECT_EQ(enum_cast_from_any_int<Color>(std::numeric_limits<uint64_t>::max()), std::nullopt);

    EXPECT_EQ(enum_cast_from_any_int<Signed>(-2), Signed::neg);
    EXPECT_EQ(enum_cast_from_any_int<Signed>(int64_t{0}), Signed::zero);
    EXPECT_EQ(enum_cast_from_any_int<Signed>(254u), std::nullopt); // Would wrap to -2.
    EXPECT_EQ(enum_cast_from_any_int<Signed>(-1), std::nullopt);
}

TEST(enum, enum_cast_from_round_float)
{
    static_assert(std::is_same_v<decltype(enum_cast_from_round_float<Color>(1.0)), std::optional<Color>>);
    EXPECT_EQ(enum_cast_from_round_float<Color>(1.0), Color::red);
    EXPECT_EQ(enum_cast_from_round_float<Color>(1.4), Color::red);
    EXPECT_EQ(enum_cast_from_round_float<Color>(0.5), Color::red); // Half rounds away from zero.
    EXPECT_EQ(enum_cast_from_round_float<Color>(1.5), Color::green);
    EXPECT_EQ(enum_cast_from_round_float<Color>(4.5f), Color::blue);
    EXPECT_EQ(enum_cast_from_round_float<Color>(0.4), std::nullopt);
    EXPECT_EQ(enum_cast_from_round_float<Color>(3.0), std::nullopt);
    // Out of range of the underlying type, NaN, infinity.
    EXPECT_EQ(enum_cast_from_round_float<Color>(257.0), std::nullopt);
    EXPECT_EQ(enum_cast_from_round_float<Color>(-0.6), std::nullopt);
    EXPECT_EQ(enum_cast_from_round_float<Color>(1e30), std::nullopt);
    EXPECT_EQ(enum_cast_from_round_float<Color>(std::numeric_limits<double>::quiet_NaN()), std::nullopt);
    EXPECT_EQ(enum_cast_from_round_float<Color>(std::numeric_limits<double>::infinity()), std::nullopt);

    EXPECT_EQ(enum_cast_from_round_float<Signed>(-2.4), Signed::neg);
    EXPECT_EQ(enum_cast_from_round_float<Signed>(-1.5), Signed::neg);
    EXPECT_EQ(enum_cast_from_round_float<Signed>(-0.4), Signed::zero);
    EXPECT_EQ(enum_cast_from_round_float<Signed>(254.0), std::nullopt);
}

namespace
{
enum class F {
    a,
    b,
    c
};

// Explicit underlying values are ignored by Flags.
enum class Sparse {
    x = 10,
    y = 100
};
} // namespace

TEST(enum, Flags)
{
    // Chaining, all().
    const auto abc = F::a | F::b | F::c;
    static_assert(std::is_same_v<std::decay_t<decltype(abc)>, Flags<F>>);
    EXPECT_TRUE(abc.any());
    EXPECT_TRUE(abc.all());
    EXPECT_TRUE(abc & F::a);
    EXPECT_TRUE(abc & F::b);
    EXPECT_TRUE(abc & F::c);

    // Setting a flag twice.
    const auto aa = F::a | F::a;
    EXPECT_TRUE(aa & F::a);
    EXPECT_FALSE(aa & F::b);
    EXPECT_FALSE(aa.all());

    // operator| returns a new value, the original is unchanged.
    const Flags<F> b = F::b;
    const auto bc = b | F::c;
    EXPECT_FALSE(b & F::c);
    EXPECT_TRUE(bc & F::c);
    EXPECT_TRUE(bc & F::b);

    // Default constructed Flags | E.
    const auto c = Flags<F>() | F::c;
    EXPECT_TRUE(c & F::c);
    EXPECT_FALSE(c & F::a);

    const auto xy = Sparse::x | Sparse::y;
    EXPECT_TRUE(xy.all());
    EXPECT_TRUE(Flags<Sparse>(Sparse::y) & Sparse::y);
    EXPECT_FALSE(Flags<Sparse>(Sparse::y) & Sparse::x);
}

TEST(enum, Flags_constexpr)
{
    constexpr auto ab = F::a | F::b;
    static_assert(ab & F::a);
    static_assert(ab & F::b);
    static_assert(!(ab & F::c));
    static_assert(ab.any() && !ab.all());
    static_assert(!Flags<F>().any());
}
