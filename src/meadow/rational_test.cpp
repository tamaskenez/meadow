#include "meadow/rational.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <sstream>
#include <unordered_set>

namespace
{
using R = Rational;
constexpr std::int64_t max64 = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t min64 = std::numeric_limits<std::int64_t>::min();

void expect_nd(const R& r, std::int64_t n, std::int64_t d)
{
    EXPECT_EQ(r.numerator(), n);
    EXPECT_EQ(r.denominator(), d);
}
} // namespace

TEST(rational, construction_normalizes)
{
    expect_nd(R(), 0, 1);
    expect_nd(R(5), 5, 1);
    expect_nd(R(-5), -5, 1);
    expect_nd(R(6, 8), 3, 4);
    expect_nd(R(-6, 8), -3, 4);
    expect_nd(R(6, -8), -3, 4);
    expect_nd(R(-6, -8), 3, 4);
    expect_nd(R(0, -7), 0, 1);
    expect_nd(R(max64, max64), 1, 1);
    expect_nd(R(-max64, max64), -1, 1);
    expect_nd(R(1, -max64), -1, max64);
    expect_nd(R(std::uint8_t{4}, 6u), 2, 3);
    expect_nd(R(std::uint64_t{max64}), max64, 1);
    R r = 7;
    expect_nd(r, 7, 1);
}

TEST(rational, constexpr_usable)
{
    constexpr R x = R(1, 3) + R(1, 6);
    static_assert(x == R(1, 2));
    static_assert(R(1, 3) < R(1, 2));
    static_assert(R(3, 4) * 4 == 3);
    static_assert(-R(1, 2) == R(-1, 2));
    static_assert(abs(R(-3, 4)) == R(3, 4));
}

TEST(rational, add_sub)
{
    expect_nd(R(1, 4) + R(1, 4), 1, 2);
    expect_nd(R(1, 6) + R(1, 3), 1, 2);
    expect_nd(R(1, 6) + R(1, 10), 4, 15);
    expect_nd(R(1, 2) + R(-1, 2), 0, 1);
    expect_nd(R(1, 3) - R(1, 2), -1, 6);
    expect_nd(R(5, 12) - R(1, 12), 1, 3);
    expect_nd(R(3, 8) + 1, 11, 8);
    expect_nd(1 + R(3, 8), 11, 8);
    expect_nd(R(3, 8) - 1, -5, 8);
    expect_nd(1 - R(3, 8), 5, 8);
    // Nested tuplets: 1/280 resolution.
    expect_nd(R(1, 5) + R(1, 7) + R(1, 8), 131, 280);
}

TEST(rational, mul_div)
{
    expect_nd(R(2, 3) * R(3, 4), 1, 2);
    expect_nd(R(-2, 3) * R(3, 4), -1, 2);
    expect_nd(R(0) * R(3, 4), 0, 1);
    expect_nd(R(2, 3) / R(4, 9), 3, 2);
    expect_nd(R(2, 3) / R(-4, 9), -3, 2);
    expect_nd(R(0) / R(-4, 9), 0, 1);
    expect_nd(R(3, 8) * 4, 3, 2);
    expect_nd(4 * R(3, 8), 3, 2);
    expect_nd(R(3, 8) * 0, 0, 1);
    expect_nd(R(3, 8) * -2, -3, 4);
    expect_nd(R(3, 8) / 6, 1, 16);
    expect_nd(R(3, 8) / -6, -1, 16);
    expect_nd(6 / R(3, 8), 16, 1);
    expect_nd(-6 / R(3, 8), -16, 1);
    expect_nd(6 / R(-4, 9), -27, 2);
    expect_nd(0 / R(-4, 9), 0, 1);
}

TEST(rational, compound_assignment_and_unary)
{
    R r(1, 2);
    r += R(1, 4);
    expect_nd(r, 3, 4);
    r -= R(1, 2);
    expect_nd(r, 1, 4);
    r *= R(2, 3);
    expect_nd(r, 1, 6);
    r /= R(1, 3);
    expect_nd(r, 1, 2);
    r += 1;
    expect_nd(r, 3, 2);
    r -= 2;
    expect_nd(r, -1, 2);
    r *= 6;
    expect_nd(r, -3, 1);
    r /= 4;
    expect_nd(r, -3, 4);
    expect_nd(-r, 3, 4);
    expect_nd(+r, -3, 4);
    expect_nd(abs(r), 3, 4);
}

TEST(rational, comparison)
{
    EXPECT_EQ(R(1, 2), R(2, 4));
    EXPECT_NE(R(1, 2), R(1, 3));
    EXPECT_LT(R(1, 3), R(1, 2));
    EXPECT_LT(R(-1, 2), R(-1, 3));
    EXPECT_LT(R(-1, 2), R(1, 3));
    EXPECT_GT(R(7, 5), R(4, 3));
    EXPECT_LE(R(2, 4), R(1, 2));
    // Would overflow with naive cross-multiplication.
    EXPECT_GT(R(max64 - 1, max64), R(max64 - 2, max64 - 1));
    EXPECT_GT(R(max64 - 2, max64 - 1), R(max64 - 3, max64 - 2));
    EXPECT_LT(R(-max64, 3), R(-max64, 5));
    EXPECT_LT(R(1, max64), R(1, max64 - 1));
    EXPECT_LT(R(0), R(1, max64));
    EXPECT_GT(R(0), R(-1, max64));

    // Mixed.
    EXPECT_TRUE(R(4, 2) == 2);
    EXPECT_TRUE(2 == R(4, 2));
    EXPECT_TRUE(R(3, 2) != 1);
    EXPECT_TRUE(R(3, 2) > 1);
    EXPECT_TRUE(R(3, 2) < 2);
    EXPECT_TRUE(1 < R(3, 2));
    EXPECT_TRUE(R(-1, 2) < 0);
    EXPECT_TRUE(R(-1, 2) > -1);
    EXPECT_TRUE(R(-1) >= -1);
    EXPECT_TRUE(R(-1) <= -1);
    // Integers outside of Rational's range.
    EXPECT_TRUE(R(max64) < std::numeric_limits<std::uint64_t>::max());
    EXPECT_TRUE(R(-max64) > min64);
    EXPECT_FALSE(R(-max64) == min64);
}

TEST(rational, large_values_without_overflow)
{
    // The gcd tricks keep intermediates small.
    expect_nd(R(1, max64) + R(1, max64), 2, max64);
    expect_nd(R(max64, 2) * R(2, max64), 1, 1);
    expect_nd(R(max64, 3) / R(max64, 6), 2, 1);
    expect_nd(R(1, 7) * max64, max64 / 7, 1);
    expect_nd(R(max64 - 1) + 1, max64, 1);
}

TEST(rational, to_double_format_stream_hash)
{
    EXPECT_EQ(R(3, 8).to_double(), 0.375);
    EXPECT_EQ(format("{}", R(3, 8)), "3/8");
    EXPECT_EQ(format("{}", R(-3, 8)), "-3/8");
    EXPECT_EQ(format("{}", R(6, 2)), "3");
    EXPECT_EQ(format("{:>5}", R(1, 2)), "  1/2");
    std::ostringstream os;
    os << R(-3, 8) << ' ' << R(4);
    EXPECT_EQ(os.str(), "-3/8 4");
    std::unordered_set<R> s{R(1, 2), R(2, 4), R(1, 3)};
    EXPECT_EQ(s.size(), 2u);
    EXPECT_TRUE(s.contains(R(3, 6)));
}

TEST(rational, check_failures)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    EXPECT_DEATH((void)R(1, 0), "");
    EXPECT_DEATH((void)(R(1) / R(0)), "");
    EXPECT_DEATH((void)(R(1) / 0), "");
    EXPECT_DEATH((void)(1 / R(0)), "");
    EXPECT_DEATH((void)R(min64), "");
    EXPECT_DEATH((void)R(std::numeric_limits<std::uint64_t>::max()), "");
    EXPECT_DEATH((void)(R(max64) + 1), "");
    EXPECT_DEATH((void)(R(-max64) - 1), "");
    EXPECT_DEATH((void)(R(max64) * 2), "");
    EXPECT_DEATH((void)(R(max64 / 2 + 1) * R(2)), "");
    EXPECT_DEATH((void)(R(1, max64) + R(1, max64 - 1)), "");
    EXPECT_DEATH((void)(R(1, 2) / max64 / 2), "");
}
