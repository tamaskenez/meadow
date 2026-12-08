#include "meadow/math.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <random>

namespace
{
void expectDoubleEq(pair<double, double> a, pair<double, double> b)
{
    EXPECT_NEAR(a.first, b.first, 1e-10);
    EXPECT_NEAR(a.second, b.second, 1e-10);
}

#if MEADOW_HAS_EIGEN == 1
pair<double, double> callExtremumOfParabola(initializer_list<double> xs, initializer_list<double> ys)
{
    vector<double> vxs(xs);
    vector<double> vys(ys);
    return extremumOfParabola<double, double, double>(span(vxs.data(), vxs.size()), span(vys.data(), vys.size()));
}
#endif

} // namespace

TEST(math, extremum_of_parabola)
{
    expectDoubleEq(extremum_of_parabola(-1, 0, -1), pair(0.0, 0.0));
    expectDoubleEq(extremum_of_parabola(1, 0, 1), pair(0.0, 0.0));
    expectDoubleEq(extremum_of_parabola(-1, 1, -1), pair(0.0, 1.0));
    expectDoubleEq(extremum_of_parabola(1, -1, 1), pair(0.0, -1.0));
    expectDoubleEq(extremum_of_parabola(-1, 1, 1), pair(0.5, 1.25));
    expectDoubleEq(extremum_of_parabola(-5, 2, 1), pair(0.375, 2.5625));
}

#if MEADOW_HAS_EIGEN == 1
TEST(math, extremumOfParabola2)
{
    expectDoubleEq(callExtremumOfParabola({-1, 0, 1}, {-1, 0, -1}), pair(0.0, 0.0));
    expectDoubleEq(callExtremumOfParabola({-1, 0, 1}, {1, 0, 1}), pair(0.0, 0.0));
    expectDoubleEq(callExtremumOfParabola({-1, 0, 1}, {-1, 1, -1}), pair(0.0, 1.0));
    expectDoubleEq(callExtremumOfParabola({-1, 0, 1}, {1, -1, 1}), pair(0.0, -1.0));
    expectDoubleEq(callExtremumOfParabola({-1, 0, 1}, {-1, 1, 1}), pair(0.5, 1.25));
    expectDoubleEq(callExtremumOfParabola({-1, 0, 1}, {-5, 2, 1}), pair(0.375, 2.5625));

    expectDoubleEq(callExtremumOfParabola({5, 7, 11}, {2, 5, 3}), pair(8.250000000000000, 5.520833333333333));
    expectDoubleEq(callExtremumOfParabola({-5, -7, -11}, {-2, -5, -3}), pair(-8.250000000000000, -5.520833333333333));
    expectDoubleEq(
      callExtremumOfParabola({-40, 121, 542}, {1000, 1234, -321}), pair(122.67289011061459, 1234.024749489852184)
    );

    expectDoubleEq(
      callExtremumOfParabola(
        {14, 15, 1, 3, -2, 9, 15}, {382.2619, 465.5079, -30.9207, 78.0318, -0.4457, 67.0521, 505.4352}
      ),
      pair(1.6925948689722556, -14.222691885565183)
    );
}
#endif

#if MEADOW_HAS_EIGEN == 1
TEST(math, extremumOfParabola_float_instantiations)
{
    // f(x) = -2 (x - 1.5)^2 + 4
    const vector<int> xi = {0, 1, 3};
    const vector<float> xf = {0, 1, 3};
    const vector<float> yf = {-0.5f, 3.5f, -0.5f};
    const auto ri = extremumOfParabola<float, int, float>(span<const int>(xi), span<const float>(yf));
    EXPECT_FLOAT_EQ(ri.first, 1.5f);
    EXPECT_FLOAT_EQ(ri.second, 4.0f);
    const auto rf = extremumOfParabola<float, float, float>(span<const float>(xf), span<const float>(yf));
    EXPECT_FLOAT_EQ(rf.first, 1.5f);
    EXPECT_FLOAT_EQ(rf.second, 4.0f);
    // More than 3 points (least squares), exact data.
    const vector<int> xi5 = {-1, 0, 1, 2, 3};
    vector<float> yf5;
    for (int x : xi5) {
        yf5.push_back(-2 * square(float(x) - 1.5f) + 4);
    }
    const auto r5 = extremumOfParabola<float, int, float>(span<const int>(xi5), span<const float>(yf5));
    EXPECT_NEAR(r5.first, 1.5f, 1e-5);
    EXPECT_NEAR(r5.second, 4.0f, 1e-5);
}
#endif

TEST(math, is_even)
{
    EXPECT_FALSE(is_even(-3));
    EXPECT_TRUE(is_even(-2));
    EXPECT_FALSE(is_even(-1));
    EXPECT_TRUE(is_even(0));
    EXPECT_FALSE(is_even(1));
    EXPECT_TRUE(is_even(2));
    EXPECT_FALSE(is_even(3));
}

TEST(math, is_odd)
{
    EXPECT_TRUE(is_odd(-3));
    EXPECT_FALSE(is_odd(-2));
    EXPECT_TRUE(is_odd(-1));
    EXPECT_FALSE(is_odd(0));
    EXPECT_TRUE(is_odd(1));
    EXPECT_FALSE(is_odd(2));
    EXPECT_TRUE(is_odd(3));
}

template<class T>
void test_sgn_floating()
{
    using std::numeric_limits;
    static_assert(std::is_same_v<std::decay_t<decltype(sgn(T(0)))>, T>);
    EXPECT_TRUE(std::isnan(sgn(numeric_limits<T>::quiet_NaN())));
    EXPECT_TRUE(std::isnan(sgn(numeric_limits<T>::signaling_NaN())));
    EXPECT_EQ(sgn(-std::numeric_limits<T>::infinity()), T(-1));
    EXPECT_EQ(sgn(T(-10)), T(-1));
    EXPECT_EQ(sgn(-numeric_limits<T>::denorm_min()), T(-1));
    EXPECT_EQ(sgn(T(0)), T(0));
    EXPECT_EQ(sgn(numeric_limits<T>::denorm_min()), T(1));
    EXPECT_EQ(sgn(T(10)), T(1));
    EXPECT_EQ(sgn(numeric_limits<T>::infinity()), T(1));
}

TEST(math, sgn_floating)
{
    test_sgn_floating<float>();
    test_sgn_floating<double>();
}

TEST(math, sgn_unsigned_integral)
{
    uint8_t x = 0;
    do {
        const auto sgn_x = sgn(x);
        static_assert(std::is_same_v<std::decay_t<decltype(sgn_x)>, uint8_t>);
        if (x == 0) {
            EXPECT_EQ(sgn_x, uint8_t(0));
        } else {
            EXPECT_EQ(sgn_x, uint8_t(1));
        }
    } while (x++ != 255);
}

TEST(math, sgn_signed_integral)
{
    int8_t x = -128;
    do {
        const auto sgn_x = sgn(x);
        static_assert(std::is_same_v<std::decay_t<decltype(sgn_x)>, int8_t>);
        if (x == 0) {
            EXPECT_EQ(sgn_x, int8_t(0));
        } else {
            EXPECT_EQ(sgn_x, int8_t(x < 0 ? -1 : 1));
        }
    } while (x++ != 127);
}

TEST(math, modulo_floating_point)
{
    constexpr double M = 2.5;
    for (int i : vi::iota(-10, 10)) {
        EXPECT_EQ(modulo(0.0 + i * M, M), 0.0);
        EXPECT_EQ(modulo(0.5 + i * M, M), 0.5);
        EXPECT_EQ(modulo(2.0 + i * M, M), 2.0);
    }
}

TEST(math, module_integral)
{
    constexpr int M = 25;
    for (int i : vi::iota(-10, 10)) {
        EXPECT_EQ(modulo(0 + i * M, M), 0);
        EXPECT_EQ(modulo(5 + i * M, M), 5);
        EXPECT_EQ(modulo(20 + i * M, M), 20);
    }
}

static void test_regspace(double begin, double end, double step, const vector<double>& expected)
{
#ifndef NDEBUG
    if (expected.empty()) {
        return;
    }
#endif
    auto r = regspace(begin, step, end);

    ASSERT_EQ(r.size(), expected.size());
    for (size_t i = 0; i < r.size(); ++i) {
        ASSERT_DOUBLE_EQ(r[i], expected[i]);
    }
}

static void test_regspace(int begin, int end, int step, const vector<int>& expected)
{
#ifndef NDEBUG
    if (expected.empty()) {
        return;
    }
#endif
    auto r = regspace(begin, step, end);

    ASSERT_EQ(r.size(), expected.size());
    for (size_t i = 0; i < r.size(); ++i) {
        ASSERT_EQ(r[i], expected[i]);
    }
}

TEST(math, regspace)
{
    test_regspace(1.0, 1.0, -0.3, {1.0});
    test_regspace(1.0, 1.0, 0.0, {});
    test_regspace(1.0, 1.0, 0.3, {1.0});
    test_regspace(1.0, 2.0, -0.3, {});
    test_regspace(1.0, 2.0, 0.0, {});
    test_regspace(1.0, 2.0, 0.3, {1.0, 1.3, 1.6, 1.9});
    test_regspace(2.0, 1.0, -0.3, {2.0, 1.7, 1.4, 1.1});
    test_regspace(2.0, 1.0, 0.0, {});
    test_regspace(2.0, 1.0, 0.3, {});
    test_regspace(1.0, 1.0, -1.0, {1.0});
    test_regspace(1.0, 1.0, 1.0, {1.0});
    test_regspace(1.0, 2.0, -1.0, {});
    test_regspace(1.0, 2.0, 1.0, {1.0, 2.0});
    test_regspace(2.0, 1.0, -1.0, {2.0, 1.0});
    test_regspace(2.0, 1.0, 1.0, {});
    test_regspace(1.0, 1.0, -2.0, {1.0});
    test_regspace(1.0, 1.0, 2.0, {1.0});
    test_regspace(1.0, 2.0, -2.0, {});
    test_regspace(1.0, 2.0, 2.0, {1.0});
    test_regspace(2.0, 1.0, -2.0, {2.0});
    test_regspace(2.0, 1.0, 2.0, {});
    test_regspace(0.0, 1.0, 0.1, {0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0});
    test_regspace(0.0, 1.0, 1.0 / 3.0, {0.0, 1.0 / 3.0, 2.0 / 3.0, 1.0});
    test_regspace(0.0, -1.0, -1.0 / 3.0, {0.0, -1.0 / 3.0, -2.0 / 3.0, -1.0});
    test_regspace(0.0, 2.0, 2.0 / 3.0, {0.0, 2.0 / 3.0, 4.0 / 3.0, 2.0});

    test_regspace(1, 1, -1, {1});
    test_regspace(1, 1, 0, {});
    test_regspace(1, 1, 1, {1});

    test_regspace(1, 2, -1, {});
    test_regspace(1, 2, 0, {});
    test_regspace(1, 2, 1, {1, 2});

    test_regspace(2, 1, -1, {2, 1});
    test_regspace(2, 1, 0, {});
    test_regspace(2, 1, 1, {});

    test_regspace(1, 1, -1, {1});
    test_regspace(1, 1, 1, {1});
    test_regspace(1, 2, -1, {});
    test_regspace(1, 2, 1, {1, 2});
    test_regspace(2, 1, -1, {2, 1});
    test_regspace(2, 1, 1, {});
    test_regspace(1, 1, -2, {1});
    test_regspace(1, 1, 2, {1});
    test_regspace(1, 2, -2, {});
    test_regspace(1, 2, 2, {1});
    test_regspace(2, 1, -2, {2});
    test_regspace(2, 1, 2, {});
    test_regspace(0, 3, 1, {0, 1, 2, 3});
    test_regspace(0, -3, -1, {0, -1, -2, -3});
    test_regspace(0, 4, 2, {0, 2, 4});
    test_regspace(0, -4, -2, {0, -2, -4});
    test_regspace(0, 4, 3, {0, 3});
    test_regspace(0, -4, -3, {0, -3});
}

static void test_floor_frac(double x, double i, double f)
{
    auto [integral, fractional] = floor_frac(x);
    EXPECT_DOUBLE_EQ(i, integral);
    EXPECT_DOUBLE_EQ(f, fractional);
}

TEST(math, floor_frac)
{
    test_floor_frac(1.5, 1, 0.5);
    test_floor_frac(1.0, 1, 0);
    test_floor_frac(0.9, 0, 0.9);
    test_floor_frac(0.1, 0, 0.1);
    test_floor_frac(0.0, 0, 0);
    test_floor_frac(-0.0, 0, 0);
    test_floor_frac(-0.1, -1, 0.9);
    test_floor_frac(-0.9, -1, 0.1);
    test_floor_frac(-1.0, -1, 0);
    test_floor_frac(-1.5, -2, 0.5);
}

static void test_ifloor_frac(double x, int i, double f)
{
    auto [integral, fractional] = ifloor_frac<int>(x);
    EXPECT_EQ(i, integral);
    EXPECT_DOUBLE_EQ(f, fractional);
}

TEST(math, ifloor_frac)
{
    test_ifloor_frac(1.5, 1, 0.5);
    test_ifloor_frac(1.0, 1, 0);
    test_ifloor_frac(0.9, 0, 0.9);
    test_ifloor_frac(0.1, 0, 0.1);
    test_ifloor_frac(0.0, 0, 0);
    test_ifloor_frac(-0.0, 0, 0);
    test_ifloor_frac(-0.1, -1, 0.9);
    test_ifloor_frac(-0.9, -1, 0.1);
    test_ifloor_frac(-1.0, -1, 0);
    test_ifloor_frac(-1.5, -2, 0.5);
}

namespace
{
RunningStat makeRunningStat(std::initializer_list<double> samples)
{
    RunningStat rs;
    for (auto s : samples) {
        rs(s);
    }
    return rs;
}
} // namespace

// The queries assert on an insufficient number of samples, they return NaN only when asserts are disabled.
TEST(math, RunningStat_empty)
{
    const RunningStat rs;
    EXPECT_EQ(rs.count(), 0u);
#ifdef NDEBUG
    EXPECT_TRUE(std::isnan(rs.mean()));
    EXPECT_TRUE(std::isnan(rs.var()));
    EXPECT_TRUE(std::isnan(rs.var(VarianceNorm::population)));
    EXPECT_TRUE(std::isnan(rs.stddev()));
    EXPECT_TRUE(std::isnan(rs.min()));
    EXPECT_TRUE(std::isnan(rs.max()));
    EXPECT_TRUE(std::isnan(rs.range()));
#endif
}

TEST(math, RunningStat_single_sample)
{
    const auto rs = makeRunningStat({3.5});
    EXPECT_EQ(rs.count(), 1u);
    EXPECT_DOUBLE_EQ(rs.mean(), 3.5);
#ifdef NDEBUG
    EXPECT_TRUE(std::isnan(rs.var()));
#endif
    EXPECT_DOUBLE_EQ(rs.var(VarianceNorm::population), 0.0);
    EXPECT_DOUBLE_EQ(rs.stddev(VarianceNorm::population), 0.0);
    EXPECT_DOUBLE_EQ(rs.min(), 3.5);
    EXPECT_DOUBLE_EQ(rs.max(), 3.5);
    EXPECT_DOUBLE_EQ(rs.range(), 0.0);
}

TEST(math, RunningStat_moments)
{
    const auto rs = makeRunningStat({2, 4, 4, 4, 5, 5, 7, 9});
    EXPECT_EQ(rs.count(), 8u);
    EXPECT_DOUBLE_EQ(rs.mean(), 5.0);
    EXPECT_DOUBLE_EQ(rs.var(VarianceNorm::population), 4.0);
    EXPECT_DOUBLE_EQ(rs.stddev(VarianceNorm::population), 2.0);
    EXPECT_DOUBLE_EQ(rs.var(), 32.0 / 7);
    EXPECT_DOUBLE_EQ(rs.stddev(), sqrt(32.0 / 7));
    EXPECT_DOUBLE_EQ(rs.min(), 2.0);
    EXPECT_DOUBLE_EQ(rs.max(), 9.0);
    EXPECT_DOUBLE_EQ(rs.range(), 7.0);
}

TEST(math, RunningStat_negative_samples)
{
    const auto rs = makeRunningStat({-1.0, -3.0, 2.0});
    EXPECT_DOUBLE_EQ(rs.mean(), -2.0 / 3);
    EXPECT_DOUBLE_EQ(rs.var(), 19.0 / 3);
    EXPECT_DOUBLE_EQ(rs.min(), -3.0);
    EXPECT_DOUBLE_EQ(rs.max(), 2.0);
    EXPECT_DOUBLE_EQ(rs.range(), 5.0);
}

// The variance of samples with a large offset is where the naive sum-of-squares formula loses all precision.
TEST(math, RunningStat_large_offset)
{
    const double offset = 1e9;
    const auto rs = makeRunningStat({offset + 4, offset + 7, offset + 13, offset + 16});
    EXPECT_DOUBLE_EQ(rs.mean(), offset + 10);
    EXPECT_DOUBLE_EQ(rs.var(), 30.0);
    EXPECT_DOUBLE_EQ(rs.var(VarianceNorm::population), 22.5);
}

TEST(math, RunningStat_reset)
{
    auto rs = makeRunningStat({1.0, 2.0});
    rs.reset();
    EXPECT_EQ(rs.count(), 0u);

    rs(8.0);
    EXPECT_EQ(rs.count(), 1u);
    EXPECT_DOUBLE_EQ(rs.mean(), 8.0);
    EXPECT_DOUBLE_EQ(rs.max(), 8.0);
}

TEST(math, divide_and_floor)
{
    for (int i = -9; i <= 9; ++i) {
        for (int j = -9; j <= 9; ++j) {
            if (j == 0) {
                continue;
            }
            EXPECT_EQ(divide_and_floor(i, j), ifloor<int>(ifcast<double>(i) / ifcast<double>(j)));
        }
    }
}

TEST(math, divide_and_ceil)
{
    EXPECT_EQ(divide_and_ceil(7, 2), 4);
    EXPECT_EQ(divide_and_ceil(-7, 2), -3);
    EXPECT_EQ(divide_and_ceil(7, -2), -3);
    EXPECT_EQ(divide_and_ceil(-7, -2), 4);
    EXPECT_EQ(divide_and_ceil(1, 9), 1);
    EXPECT_EQ(divide_and_ceil(-1, 9), 0);
    for (int i = -9; i <= 9; ++i) {
        for (int j = -9; j <= 9; ++j) {
            if (j == 0) {
                continue;
            }
            EXPECT_EQ(divide_and_ceil(i, j), iceil<int>(ifcast<double>(i) / ifcast<double>(j)))
              << format("{} / {}", i, j);
        }
    }
    // Extremes, no overflow.
    constexpr auto imax = std::numeric_limits<int>::max();
    constexpr auto imin = std::numeric_limits<int>::min();
    EXPECT_EQ(divide_and_ceil(imax, 2), imax / 2 + 1);
    EXPECT_EQ(divide_and_ceil(imin, 2), imin / 2);
    EXPECT_EQ(divide_and_ceil(imin + 1, 2), imin / 2 + 1);
    EXPECT_EQ(divide_and_ceil(imax, imax), 1);
    EXPECT_EQ(divide_and_ceil(imin, imin), 1);
    EXPECT_EQ(divide_and_ceil(imax, imin), 0);
    EXPECT_EQ(divide_and_ceil(imin, imax), -1);
    EXPECT_EQ(divide_and_ceil(imin, -2), -(imin / 2));
    EXPECT_EQ(divide_and_ceil(imax, -1), -imax);
}

TEST(math, divide_and_round_upwards)
{
    EXPECT_EQ(divide_and_round_upwards(10, 4), 3);
    EXPECT_EQ(divide_and_round_upwards(-10, 4), -2);
    for (int i = -9; i <= 9; ++i) {
        for (int j = -9; j <= 9; ++j) {
            if (j == 0) {
                continue;
            }
            const auto actual = divide_and_round_upwards(i, j);
            const auto expected = ifloor<int>(ifcast<double>(i) / ifcast<double>(j) + 0.5);
            EXPECT_EQ(actual, expected);
        }
    }
}

TEST(math, divide_and_round_away)
{
    EXPECT_EQ(divide_and_round_away(10, 4), 3);
    EXPECT_EQ(divide_and_round_away(-10, 4), -3);
    for (int i = -9; i <= 9; ++i) {
        for (int j = -9; j <= 9; ++j) {
            if (j == 0) {
                continue;
            }
            const auto actual = divide_and_round_away(i, j);
            const auto expected = iround<int>(ifcast<double>(i) / ifcast<double>(j));
            EXPECT_EQ(actual, expected);
        }
    }
}

namespace
{
template<class X, class Y>
concept can_divide_and_floor = requires(X x, Y y) { divide_and_floor(x, y); };

template<class X, class Y>
concept can_divide_and_ceil = requires(X x, Y y) { divide_and_ceil(x, y); };

template<class X, class Y>
concept can_divide_and_round_upwards = requires(X x, Y y) { divide_and_round_upwards(x, y); };

template<class X, class Y>
concept can_divide_and_round_away = requires(X x, Y y) { divide_and_round_away(x, y); };
} // namespace

TEST(math, integer_division_signedness_and_types)
{
    static_assert(!can_divide_and_floor<int, unsigned>);
    static_assert(!can_divide_and_floor<unsigned, int>);
    static_assert(!can_divide_and_ceil<int, unsigned>);
    static_assert(!can_divide_and_ceil<unsigned, int>);
    static_assert(!can_divide_and_round_upwards<int, unsigned>);
    static_assert(!can_divide_and_round_away<long long, unsigned>);
    static_assert(can_divide_and_floor<short, long long>);
    static_assert(can_divide_and_floor<unsigned char, unsigned>);

    static_assert(std::is_same_v<decltype(divide_and_floor(short(-7), 2LL)), long long>);
    EXPECT_EQ(divide_and_floor(short(-7), 2LL), -4LL);
    static_assert(std::is_same_v<decltype(divide_and_ceil(short(-7), 2LL)), long long>);
    EXPECT_EQ(divide_and_ceil(short(-7), 2LL), -3LL);
    EXPECT_EQ(divide_and_round_away(short(-7), 2LL), -4LL);
    EXPECT_EQ(divide_and_round_upwards(short(-7), 2LL), -3LL);

    // Usable in constant expressions.
    static_assert(divide_and_floor(-7, 2) == -4);
    static_assert(divide_and_ceil(-7, 2) == -3);
    static_assert(divide_and_round_upwards(-7, 2) == -3);
    static_assert(divide_and_round_away(-7, 2) == -4);
}

TEST(math, integer_division_unsigned)
{
    for (unsigned i = 0; i <= 19; ++i) {
        for (unsigned j = 1; j <= 9; ++j) {
            const double d = ifcast<double>(i) / ifcast<double>(j);
            EXPECT_EQ(divide_and_floor(i, j), ifloor<unsigned>(d));
            EXPECT_EQ(divide_and_ceil(i, j), iceil<unsigned>(d));
            EXPECT_EQ(divide_and_round_upwards(i, j), ifloor<unsigned>(d + 0.5));
            EXPECT_EQ(divide_and_round_away(i, j), iround<unsigned>(d));
        }
    }
    constexpr auto umax = std::numeric_limits<unsigned>::max();
    EXPECT_EQ(divide_and_floor(umax, 2u), 2147483647u);
    EXPECT_EQ(divide_and_ceil(umax, 2u), 2147483648u);
    EXPECT_EQ(divide_and_ceil(umax, umax), 1u);
    EXPECT_EQ(divide_and_ceil(1u, umax), 1u);
    EXPECT_EQ(divide_and_ceil(0u, umax), 0u);
    EXPECT_EQ(divide_and_round_upwards(umax, 2u), 2147483648u);
    EXPECT_EQ(divide_and_round_away(umax, 2u), 2147483648u);
    EXPECT_EQ(divide_and_round_away(umax, umax), 1u);
    EXPECT_EQ(divide_and_round_away(umax / 2, umax), 0u);
    EXPECT_EQ(divide_and_round_away(umax / 2 + 1, umax), 1u);
}

TEST(math, integer_division_limits)
{
    constexpr int imin = std::numeric_limits<int>::min();
    constexpr int imax = std::numeric_limits<int>::max();

    EXPECT_EQ(divide_and_floor(imin, 2), -1073741824);
    EXPECT_EQ(divide_and_floor(imin + 1, 2), -1073741824);
    EXPECT_EQ(divide_and_floor(imax, 2), 1073741823);
    EXPECT_EQ(divide_and_floor(imin, -2), 1073741824);
    EXPECT_EQ(divide_and_floor(imax, -1), -imax);
    EXPECT_EQ(divide_and_floor(5, imin), -1);
    EXPECT_EQ(divide_and_floor(-5, imin), 0);
    EXPECT_EQ(divide_and_floor(imin, imin), 1);
    EXPECT_EQ(divide_and_floor(imax, imin), -1);
    EXPECT_EQ(divide_and_floor(imin, imax), -2);

    EXPECT_EQ(divide_and_round_upwards(imax, 4), 536870912);
    EXPECT_EQ(divide_and_round_away(imax, 4), 536870912);
    EXPECT_EQ(divide_and_round_away(imin, 4), -536870912);
    EXPECT_EQ(divide_and_round_away(imin + 2, 4), -536870912);
    EXPECT_EQ(divide_and_round_upwards(imin + 2, 4), -536870911);
    EXPECT_EQ(divide_and_round_away(imax, imin), -1);
    EXPECT_EQ(divide_and_round_upwards(imax, imin), -1);
    EXPECT_EQ(divide_and_round_away(imin, imax), -1);
    EXPECT_EQ(divide_and_round_away(imin, imin), 1);
    EXPECT_EQ(divide_and_round_away(-1073741824, imin), 1);
    EXPECT_EQ(divide_and_round_upwards(-1073741824, imin), 1);
    EXPECT_EQ(divide_and_round_away(1073741824, imin), -1);
    EXPECT_EQ(divide_and_round_upwards(1073741824, imin), 0);
    EXPECT_EQ(divide_and_round_away(1073741823, imin), 0);

    constexpr int64_t lmin = std::numeric_limits<int64_t>::min();
    constexpr int64_t lmax = std::numeric_limits<int64_t>::max();
    EXPECT_EQ(divide_and_floor(lmin, int64_t(3)), INT64_C(-3074457345618258603));
    EXPECT_EQ(divide_and_round_away(lmin, int64_t(3)), INT64_C(-3074457345618258603));
    EXPECT_EQ(divide_and_round_upwards(lmin, int64_t(3)), INT64_C(-3074457345618258603));
    EXPECT_EQ(divide_and_floor(lmax, lmin), -1);
    EXPECT_EQ(divide_and_round_away(lmax, int64_t(2)), lmax / 2 + 1);
    EXPECT_EQ(divide_and_round_upwards(lmin + 1, int64_t(2)), lmin / 2 + 1);
    EXPECT_EQ(divide_and_round_away(lmin + 1, int64_t(2)), lmin / 2);
}

TEST(math, square)
{
    static_assert(std::is_same_v<decltype(square(2)), int>);
    static_assert(std::is_same_v<decltype(square(2.0f)), float>);
    static_assert(std::is_same_v<decltype(square(int64_t{2})), int64_t>);
    static_assert(square(-3) == 9);
    // Types narrower than int are promoted, so the result doesn't wrap around.
    static_assert(std::is_same_v<decltype(square(int8_t{2})), int>);
    static_assert(std::is_same_v<decltype(square(uint8_t{2})), int>);
    static_assert(std::is_same_v<decltype(square(int16_t{2})), int>);
    static_assert(std::is_same_v<decltype(square('a')), int>);
    static_assert(square(int8_t{100}) == 10'000);
    static_assert(square(int8_t{-128}) == 16'384);
    static_assert(square(uint8_t{255}) == 65'025);
    static_assert(square(int16_t{-32768}) == 1'073'741'824);
    EXPECT_EQ(square(0), 0);
    EXPECT_EQ(square(-7), 49);
    EXPECT_EQ(square(3u), 9u);
    EXPECT_EQ(square(int64_t{3'000'000'000}), int64_t{9'000'000'000'000'000'000});
    EXPECT_DOUBLE_EQ(square(-1.5), 2.25);
    EXPECT_FLOAT_EQ(square(0.5f), 0.25f);
    EXPECT_TRUE(std::isinf(square(1e200)));
    EXPECT_TRUE(std::isnan(square(std::numeric_limits<double>::quiet_NaN())));
}

TEST(math, extremum_of_parabola_more)
{
    // f(x) = a (x - x0)^2 + y0, sampled at -1, 0, 1.
    for (double a : {-3.0, -0.5, 0.25, 2.0}) {
        for (double x0 : {-0.9, -0.3, 0.0, 0.4, 0.75, 2.5}) {
            const double y0 = 1.7;
            auto f = [&](double x) {
                return a * square(x - x0) + y0;
            };
            expectDoubleEq(extremum_of_parabola(f(-1), f(0), f(1)), pair(x0, y0));
        }
    }
    // Constant offset doesn't change x.
    expectDoubleEq(extremum_of_parabola(1e6 - 1, 1e6 + 1, 1e6 + 1), pair(0.5, 1e6 + 1.25));

    // Degenerate: a == 0 (a line) divides by zero.
    const auto line = extremum_of_parabola(0, 1, 2);
    EXPECT_TRUE(std::isinf(line.first));
    EXPECT_TRUE(std::isnan(line.second));
    const auto constant = extremum_of_parabola(1, 1, 1);
    EXPECT_TRUE(std::isnan(constant.first));
    EXPECT_TRUE(std::isnan(constant.second));
}

TEST(math, is_even_is_odd_types_and_limits)
{
    static_assert(is_even(0u) && is_odd(1u));
    static_assert(is_odd(std::numeric_limits<unsigned>::max()));
    static_assert(is_even(std::numeric_limits<int>::min()));
    static_assert(is_odd(std::numeric_limits<int>::max()));
    static_assert(is_even(std::numeric_limits<int64_t>::min()));
    static_assert(is_odd(std::numeric_limits<int64_t>::min() + 1));
    static_assert(is_even(int8_t{-128}) && is_odd(int8_t{-127}));
    static_assert(is_odd(uint8_t{255}) && is_even(uint8_t{254}));
    for (int i = -100; i <= 100; ++i) {
        EXPECT_NE(is_even(i), is_odd(i)) << i;
        EXPECT_EQ(is_even(i), i % 2 == 0) << i;
    }
}

TEST(math, sgn_more)
{
    // The sign of zero is kept.
    EXPECT_FALSE(std::signbit(sgn(0.0)));
    EXPECT_TRUE(std::signbit(sgn(-0.0)));
    EXPECT_EQ(sgn(-0.0), 0.0);
    EXPECT_EQ(sgn(std::numeric_limits<double>::lowest()), -1.0);
    EXPECT_EQ(sgn(std::numeric_limits<double>::max()), 1.0);

    EXPECT_EQ(sgn(std::numeric_limits<int64_t>::min()), int64_t{-1});
    EXPECT_EQ(sgn(std::numeric_limits<int64_t>::max()), int64_t{1});
    EXPECT_EQ(sgn(int64_t{0}), int64_t{0});
    EXPECT_EQ(sgn(std::numeric_limits<int>::min()), -1);
    EXPECT_EQ(sgn(std::numeric_limits<uint64_t>::max()), uint64_t{1});
}

namespace
{
template<class X, class Y>
concept can_modulo = requires(X x, Y y) { modulo(x, y); };
} // namespace

TEST(math, modulo_integral_types_and_limits)
{
    // Mixed signedness is rejected: -1 would be converted to a huge unsigned value.
    static_assert(!can_modulo<int, unsigned>);
    static_assert(!can_modulo<unsigned, int>);
    static_assert(can_modulo<int8_t, int64_t>);
    static_assert(can_modulo<double, double>);
    static_assert(std::is_same_v<decltype(modulo(int8_t{-1}, int8_t{3})), int>);
    static_assert(std::is_same_v<decltype(modulo(-1, int64_t{3})), int64_t>);
    static_assert(std::is_same_v<decltype(modulo(7u, 3u)), unsigned>);
    static_assert(modulo(-1, 3) == 2);

    EXPECT_EQ(modulo(-1, 3), 2);
    EXPECT_EQ(modulo(-3, 3), 0);
    EXPECT_EQ(modulo(-4, 3), 2);
    EXPECT_EQ(modulo(4, 3), 1);
    EXPECT_EQ(modulo(0, 1), 0);
    EXPECT_EQ(modulo(-5, 1), 0);
    EXPECT_EQ(modulo(7u, 3u), 1u);
    EXPECT_EQ(modulo(int8_t{-128}, int8_t{127}), 126);
    EXPECT_EQ(modulo(-1, int64_t{1} << 40), (int64_t{1} << 40) - 1);

    // No intermediate overflow.
    constexpr int imin = std::numeric_limits<int>::min();
    constexpr int imax = std::numeric_limits<int>::max();
    EXPECT_EQ(modulo(imax - 1, imax), imax - 1);
    EXPECT_EQ(modulo(imax, imax), 0);
    EXPECT_EQ(modulo(-1, imax), imax - 1);
    EXPECT_EQ(modulo(imin, imax), imax - 1);
    EXPECT_EQ(modulo(imin, 2), 0);
    EXPECT_EQ(modulo(imin + 1, imax), 0);
    constexpr auto umax = std::numeric_limits<unsigned>::max();
    EXPECT_EQ(modulo(umax - 1, umax), umax - 1);
    EXPECT_EQ(modulo(umax, umax), 0u);
}

TEST(math, modulo_floating_point_more)
{
    static_assert(std::is_same_v<decltype(modulo(1.0f, 2.0f)), float>);
    EXPECT_DOUBLE_EQ(modulo(-0.5, 2.0), 1.5);
    EXPECT_DOUBLE_EQ(modulo(-2.0, 2.0), 0.0);
    EXPECT_DOUBLE_EQ(modulo(5.25, 2.0), 1.25);
    EXPECT_FLOAT_EQ(modulo(-0.25f, 1.0f), 0.75f);
    // The result is in [0, y).
    for (double x = -10; x <= 10; x += 0.37) {
        const double m = modulo(x, 1.5);
        EXPECT_GE(m, 0.0) << x;
        EXPECT_LT(m, 1.5) << x;
    }
    EXPECT_TRUE(std::isnan(modulo(std::numeric_limits<double>::quiet_NaN(), 1.0)));
    EXPECT_TRUE(std::isnan(modulo(std::numeric_limits<double>::infinity(), 1.0)));
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(math, modulo_non_positive_divisor_asserts)
{
    EXPECT_DEATH((void)modulo(1, 0), "");
    EXPECT_DEATH((void)modulo(1, -3), "");
    EXPECT_DEATH((void)modulo(1.0, 0.0), "");
    EXPECT_DEATH((void)modulo(1.0, -1.0), "");
}
#endif

TEST(math, in_cc_co_oo_range)
{
    for (int x = -1; x <= 4; ++x) {
        EXPECT_EQ(in_cc_range(x, 0, 3), 0 <= x && x <= 3) << x;
        EXPECT_EQ(in_co_range(x, 0, 3), 0 <= x && x < 3) << x;
        EXPECT_EQ(in_oo_range(x, 0, 3), 0 < x && x < 3) << x;
    }
    // Empty and single-point ranges.
    EXPECT_TRUE(in_cc_range(2, 2, 2));
    EXPECT_FALSE(in_co_range(2, 2, 2));
    EXPECT_FALSE(in_oo_range(2, 2, 2));

    // Floating point, boundaries, NaN.
    EXPECT_TRUE(in_cc_range(1.0, 1.0, 2.0));
    EXPECT_TRUE(in_cc_range(2.0, 1.0, 2.0));
    EXPECT_TRUE(in_co_range(1.0, 1.0, 2.0));
    EXPECT_FALSE(in_co_range(2.0, 1.0, 2.0));
    EXPECT_TRUE(in_co_range(std::nextafter(2.0, 0.0), 1.0, 2.0));
    EXPECT_FALSE(in_oo_range(1.0, 1.0, 2.0));
    EXPECT_TRUE(in_oo_range(std::nextafter(1.0, 2.0), 1.0, 2.0));
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(in_cc_range(nan, 0.0, 1.0));
    EXPECT_FALSE(in_co_range(nan, 0.0, 1.0));
    EXPECT_FALSE(in_oo_range(nan, 0.0, 1.0));
    constexpr double inf = std::numeric_limits<double>::infinity();
    EXPECT_TRUE(in_cc_range(inf, 0.0, inf));
    EXPECT_FALSE(in_co_range(inf, 0.0, inf));

    // Mixed types.
    EXPECT_TRUE(in_cc_range(1, 0.5, 1.5));
    EXPECT_TRUE(in_co_range(string("b"), string("a"), string("c")));
}

TEST(math, in_range_mixed_signedness)
{
    // Integers are compared by value whatever their signedness: -1 is not a huge unsigned value.
    const vector<int> v = {1, 2, 3};
    EXPECT_TRUE(in_co_range(size_t{2}, 0, v.size()));
    EXPECT_FALSE(in_co_range(size_t{3}, 0, v.size()));
    EXPECT_FALSE(in_co_range(-1, 0u, 3u));
    EXPECT_TRUE(in_co_range(5u, -1, 10));
    EXPECT_TRUE(in_cc_range(0u, -1, 1));
    EXPECT_FALSE(in_cc_range(-1, 0u, std::numeric_limits<unsigned>::max()));
    EXPECT_TRUE(in_oo_range(0u, int8_t{-1}, uint64_t{1}));
    EXPECT_FALSE(in_oo_range(std::numeric_limits<uint64_t>::max(), -1, std::numeric_limits<int64_t>::max()));
    // bool and characters are compared with the built-in operators.
    EXPECT_TRUE(in_cc_range('b', 'a', 'c'));
    EXPECT_TRUE(in_cc_range(true, false, true));

    // Usable in constant expressions.
    static_assert(in_cc_range(1, 0, 2));
    static_assert(in_co_range(0u, -1, 1));
    static_assert(!in_oo_range(-1, 0u, 2u));
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(math, in_range_invalid_range_asserts)
{
    EXPECT_DEATH((void)in_cc_range(0, 2, 1), "");
    EXPECT_DEATH((void)in_co_range(0, 2, 1), "");
    EXPECT_DEATH((void)in_oo_range(0, 2, 1), "");
    EXPECT_DEATH((void)in_co_range(0, 0u, -1), ""); // -1 < 0u by value.
}
#endif

TEST(math, minus_round)
{
    static_assert(std::is_same_v<decltype(minus_round(1.0f)), float>);
    EXPECT_NEAR(minus_round(1.3), 0.3, 1e-15);
    EXPECT_NEAR(minus_round(1.7), -0.3, 1e-15);
    EXPECT_NEAR(minus_round(-1.3), -0.3, 1e-15);
    EXPECT_NEAR(minus_round(-1.7), 0.3, 1e-15);
    // Half rounds away from zero.
    EXPECT_EQ(minus_round(1.5), -0.5);
    EXPECT_EQ(minus_round(-1.5), 0.5);
    EXPECT_EQ(minus_round(2.5), -0.5);
    EXPECT_EQ(minus_round(3.0), 0.0);
    EXPECT_FLOAT_EQ(minus_round(0.25f), 0.25f);
    // The result is in [-0.5, 0.5].
    for (double x = -5; x <= 5; x += 0.13) {
        EXPECT_LE(std::abs(minus_round(x)), 0.5) << x;
    }
}

TEST(math, equal_epsilon)
{
    EXPECT_TRUE(equal_epsilon(1.0, 1.0, 0.0));
    EXPECT_FALSE(equal_epsilon(1.0, std::nextafter(1.0, 2.0), 0.0));
    // The boundary is inclusive, both directions.
    EXPECT_TRUE(equal_epsilon(1.0, 1.5, 0.5));
    EXPECT_TRUE(equal_epsilon(1.5, 1.0, 0.5));
    EXPECT_FALSE(equal_epsilon(1.0, 1.75, 0.5));
    EXPECT_FALSE(equal_epsilon(1.75, 1.0, 0.5));
    EXPECT_TRUE(equal_epsilon(-1.0f, -1.25f, 0.25f));
    // NaN is not equal to anything; inf - inf is NaN, so inf is not equal to inf either.
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    constexpr double inf = std::numeric_limits<double>::infinity();
    EXPECT_FALSE(equal_epsilon(nan, nan, 1.0));
    EXPECT_FALSE(equal_epsilon(nan, 0.0, inf));
    EXPECT_FALSE(equal_epsilon(inf, inf, 1.0));
    EXPECT_TRUE(equal_epsilon(1e300, -1e300, inf));
    static_assert(equal_epsilon(1.0, 1.5, 0.5));
}

TEST(math, equal_epsilon_span)
{
    const vector<double> a = {1.0, 2.0, 3.0};
    const vector<double> b = {1.25, 2.0, 2.75};
    EXPECT_TRUE(equal_epsilon(span<const double>(a), span<const double>(b), 0.25));
    EXPECT_FALSE(equal_epsilon(span<const double>(a), span<const double>(b), 0.125));
    EXPECT_TRUE(equal_epsilon(span<const double>(a), span<const double>(a), 0.0));
    // Different sizes.
    EXPECT_FALSE(equal_epsilon(span<const double>(a), span<const double>(a).first(2), 1.0));
    EXPECT_FALSE(equal_epsilon(span<const double>(), span<const double>(a), 1.0));
    // Empty.
    EXPECT_TRUE(equal_epsilon(span<const double>(), span<const double>(), 0.0));
    // Only the last element differs.
    const vector<float> fa = {1, 2, 3};
    const vector<float> fb = {1, 2, 4};
    EXPECT_FALSE(equal_epsilon(span<const float>(fa), span<const float>(fb), 0.5f));
    EXPECT_TRUE(equal_epsilon(span<const float>(fa), span<const float>(fb), 1.0f));
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(math, equal_epsilon_negative_epsilon_asserts)
{
    EXPECT_DEATH((void)equal_epsilon(1.0, 1.0, -0.5), "");
}
#endif

TEST(math, round_to_digits)
{
    static_assert(std::is_same_v<decltype(round_to_digits(1.0f, 1)), float>);
    EXPECT_DOUBLE_EQ(round_to_digits(3.14159, 2), 3.14);
    EXPECT_DOUBLE_EQ(round_to_digits(3.14159, 4), 3.1416);
    EXPECT_DOUBLE_EQ(round_to_digits(3.14159, 0), 3.0);
    EXPECT_DOUBLE_EQ(round_to_digits(2.71828, 1), 2.7);
    EXPECT_DOUBLE_EQ(round_to_digits(-2.71828, 3), -2.718);
    EXPECT_DOUBLE_EQ(round_to_digits(-2.71828, 2), -2.72);
    EXPECT_DOUBLE_EQ(round_to_digits(0.004, 2), 0.0);
    // Negative num_digits rounds to multiples of powers of 10.
    EXPECT_DOUBLE_EQ(round_to_digits(1234.5, -1), 1230.0);
    EXPECT_DOUBLE_EQ(round_to_digits(1250.0, -2), 1300.0); // Half rounds away from zero.
    EXPECT_DOUBLE_EQ(round_to_digits(-1250.0, -2), -1300.0);
    EXPECT_DOUBLE_EQ(round_to_digits(1234.5, -4), 0.0);
    EXPECT_FLOAT_EQ(round_to_digits(1.23456f, 3), 1.235f);
}

TEST(math, regspace_end_with_rounding_error)
{
    // (end - begin) / step is slightly less than an integer, like MATLAB, `end` is still included.
    EXPECT_EQ(regspace(0.0, 0.1, 0.3).size(), 4u);
    EXPECT_EQ(regspace(0.0, 0.1, 0.3).back(), 0.3);
    EXPECT_EQ(regspace(0.0, 0.1, 0.7).size(), 8u);
    EXPECT_EQ(regspace(1.0, -0.1, 0.3).size(), 8u);
    EXPECT_EQ(regspace(1.0, -0.1, 0.3).back(), 0.3);
    for (int n = 1; n <= 100; ++n) {
        const double end = ifcast<double>(n) * 0.1;
        const auto r = regspace(0.0, 0.1, end);
        ASSERT_EQ(r.size(), iicast<size_t>(n + 1)) << n;
        EXPECT_EQ(r.back(), end) << n;
        const auto rf = regspace(0.0f, 0.1f, ifcast<float>(n) * 0.1f);
        ASSERT_EQ(rf.size(), iicast<size_t>(n + 1)) << n;
    }
    // But end is not reached when it's farther than the rounding error.
    EXPECT_EQ(regspace(0.0, 0.4, 1.0), (vector<double>{0.0, 0.4, 0.8}));
    EXPECT_EQ(regspace(0.0, 0.3, 1.0).size(), 4u);
    EXPECT_EQ(regspace(0.0, 1.0, 2.5), (vector<double>{0.0, 1.0, 2.0}));
    EXPECT_EQ(regspace(0.0, -1.0, -2.5), (vector<double>{0.0, -1.0, -2.0}));
    // Elements never pass end.
    for (double step : {0.01, 0.07, 0.1, 0.3, 1.0 / 3}) {
        for (double x : regspace(-1.0, step, 2.0)) {
            EXPECT_LE(x, 2.0);
        }
        for (double x : regspace(2.0, -step, -1.0)) {
            EXPECT_GE(x, -1.0);
        }
    }
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(math, regspace_invalid_asserts)
{
    EXPECT_DEATH((void)regspace(1.0, 0.0, 2.0), "");
    EXPECT_DEATH((void)regspace(1.0, -0.5, 2.0), "");
    EXPECT_DEATH((void)regspace(2.0, 0.5, 1.0), "");
    EXPECT_DEATH((void)regspace(1, 0, 2), "");
    EXPECT_DEATH((void)regspace(1, -1, 2), "");
    EXPECT_DEATH((void)regspace(2, 1, 1), "");
}
#endif

TEST(math, regspace_integral_types)
{
    static_assert(std::is_same_v<decltype(regspace(0, 1, 2)), vector<int>>);
    static_assert(std::is_same_v<decltype(regspace(int64_t{0}, int64_t{1}, int64_t{2})), vector<int64_t>>);
    EXPECT_EQ(regspace(0u, 3u, 10u), (vector<unsigned>{0, 3, 6, 9}));
    EXPECT_EQ(regspace(int64_t{-10}, int64_t{7}, int64_t{10}), (vector<int64_t>{-10, -3, 4}));
    EXPECT_EQ(regspace(5, -5, -5), (vector<int>{5, 0, -5}));
}

TEST(math, floor_frac_more)
{
    static_assert(std::is_same_v<decltype(floor_frac(1.0f)), pair<float, float>>);
    const auto [fi, ff] = floor_frac(-2.25f);
    EXPECT_EQ(fi, -3.0f);
    EXPECT_EQ(ff, 0.75f);
    const auto [li, lf] = floor_frac(1e15 + 0.5);
    EXPECT_EQ(li, 1e15);
    EXPECT_EQ(lf, 0.5);
    // Large values have no fractional part.
    EXPECT_EQ(floor_frac(1e300), pair(1e300, 0.0));
    const auto [ni, nf] = floor_frac(std::numeric_limits<double>::quiet_NaN());
    EXPECT_TRUE(std::isnan(ni));
    EXPECT_TRUE(std::isnan(nf));
    // The fractional part is in [0, 1).
    for (double x = -3; x <= 3; x += 0.17) {
        const auto [i, f] = floor_frac(x);
        EXPECT_GE(f, 0.0) << x;
        EXPECT_LT(f, 1.0) << x;
        EXPECT_NEAR(i + f, x, 1e-15) << x; // x - floor(x) may round.
    }
}

TEST(math, ifloor_frac_more)
{
    static_assert(std::is_same_v<decltype(ifloor_frac<int64_t>(1.0f)), pair<int64_t, float>>);
    EXPECT_EQ(ifloor_frac<int64_t>(-1e15 - 0.5), pair(int64_t{-1'000'000'000'000'001}, 0.5));
    EXPECT_EQ(ifloor_frac<uint8_t>(255.75), pair(uint8_t{255}, 0.75));
    EXPECT_EQ(ifloor_frac<int8_t>(-128.0f), pair(int8_t{-128}, 0.0f));
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(math, ifloor_frac_out_of_range_asserts)
{
    EXPECT_DEATH((void)ifloor_frac<uint8_t>(256.0), "");
    EXPECT_DEATH((void)ifloor_frac<uint8_t>(-0.5), "");
    EXPECT_DEATH((void)ifloor_frac<int>(std::numeric_limits<double>::quiet_NaN()), "");
}
#endif

TEST(math, RunningStat_many_samples_and_copy)
{
    RunningStat rs;
    for (int i = 1; i <= 1000; ++i) {
        rs(ifcast<double>(i));
    }
    EXPECT_EQ(rs.count(), 1000u);
    EXPECT_DOUBLE_EQ(rs.mean(), 500.5);
    EXPECT_NEAR(rs.var(VarianceNorm::population), (1000.0 * 1000.0 - 1) / 12, 1e-8);
    EXPECT_NEAR(rs.var(), 1000.0 * 1001.0 / 12, 1e-8);
    EXPECT_DOUBLE_EQ(rs.range(), 999.0);

    // Copies are independent.
    auto copy = rs;
    copy(1e6);
    EXPECT_EQ(rs.count(), 1000u);
    EXPECT_EQ(copy.count(), 1001u);
    EXPECT_DOUBLE_EQ(copy.max(), 1e6);
    EXPECT_DOUBLE_EQ(rs.max(), 1000.0);

    // Identical samples: zero variance, no negative rounding error.
    RunningStat same;
    for (int i = 0; i < 100; ++i) {
        same(0.1);
    }
    EXPECT_DOUBLE_EQ(same.mean(), 0.1);
    EXPECT_GE(same.var(), 0.0);
    EXPECT_NEAR(same.stddev(), 0.0, 1e-15);
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(math, RunningStat_precondition_asserts)
{
    const RunningStat empty;
    EXPECT_DEATH((void)empty.mean(), "");
    EXPECT_DEATH((void)empty.min(), "");
    EXPECT_DEATH((void)empty.max(), "");
    EXPECT_DEATH((void)empty.range(), "");
    EXPECT_DEATH((void)empty.var(VarianceNorm::population), "");
    RunningStat one;
    one(1.0);
    EXPECT_DEATH((void)one.var(), "");
    EXPECT_DEATH((void)one.stddev(), "");
    RunningStat rs;
    EXPECT_DEATH(rs(std::numeric_limits<double>::infinity()), "");
    EXPECT_DEATH(rs(std::numeric_limits<double>::quiet_NaN()), "");
}
#endif

namespace
{
// Random a, b in [-1e3, 1e3], from a fixed seed.
template<class T>
vector<pair<T, T>> random_ab_pairs(size_t n)
{
    std::mt19937 rng(12345);
    std::uniform_real_distribution<T> dist(T(-1e3), T(1e3));
    vector<pair<T, T>> r;
    r.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        r.emplace_back(dist(rng), dist(rng));
    }
    return r;
}

template<class T>
void test_qlerp_common()
{
    // Values where every operation is exact.
    for (auto qlerp :
         {+[](T a, T b, T t) {
              return qlerp_sym(a, b, t);
          },
          +[](T a, T b, T t) {
              return qlerp_asym(a, b, t);
          }}) {
        EXPECT_EQ(qlerp(T(2), T(6), T(0)), T(2));
        EXPECT_EQ(qlerp(T(2), T(6), T(0.25)), T(3));
        EXPECT_EQ(qlerp(T(2), T(6), T(0.5)), T(4));
        EXPECT_EQ(qlerp(T(2), T(6), T(1)), T(6));
        EXPECT_EQ(qlerp(T(6), T(2), T(0.25)), T(5)); // Decreasing.
        EXPECT_EQ(qlerp(T(3), T(3), T(0.7)), T(3));  // a == b.
        // Extrapolation.
        EXPECT_EQ(qlerp(T(2), T(6), T(-0.5)), T(0));
        EXPECT_EQ(qlerp(T(2), T(6), T(1.5)), T(8));
    }

    // Close to the exact result everywhere, with a tolerance that scales with the magnitudes.
    constexpr auto eps = std::numeric_limits<T>::epsilon();
    for (auto [a, b] : random_ab_pairs<T>(1000)) {
        for (T t : {T(0.1), T(0.3), T(0.5), T(0.77), T(0.999)}) {
            const auto exact = std::lerp(double(a), double(b), double(t));
            const auto tol = 4 * eps * (std::abs(a) + std::abs(b));
            EXPECT_NEAR(qlerp_sym(a, b, t), exact, tol);
            EXPECT_NEAR(qlerp_asym(a, b, t), exact, tol);
        }
    }
}

template<class T>
void test_qlerp_sym()
{
    for (auto [a, b] : random_ab_pairs<T>(1000)) {
        // Exact at both ends.
        EXPECT_EQ(qlerp_sym(a, b, T(0)), a);
        EXPECT_EQ(qlerp_sym(a, b, T(1)), b);
    }
}

template<class T>
void test_qlerp_asym()
{
    for (auto [a, b] : random_ab_pairs<T>(1000)) {
        // Exact at t == 0, close at t == 1.
        EXPECT_EQ(qlerp_asym(a, b, T(0)), a);
        EXPECT_NEAR(qlerp_asym(a, b, T(1)), b, 4 * std::numeric_limits<T>::epsilon() * (std::abs(a) + std::abs(b)));

        // Monotonic over consecutive representable t values.
        for (T t0 : {T(0), T(0.3), T(0.5), T(0.9)}) {
            T t = t0;
            T prev = qlerp_asym(a, b, t);
            for (int i = 0; i < 100; ++i) {
                t = std::nextafter(t, T(2));
                const T x = qlerp_asym(a, b, t);
                if (b >= a) {
                    EXPECT_GE(x, prev);
                } else {
                    EXPECT_LE(x, prev);
                }
                prev = x;
            }
        }
    }
}
} // namespace

TEST(math, qlerp_constexpr)
{
    static_assert(qlerp_sym(2.0f, 6.0f, 0.5f) == 4.0f);
    static_assert(qlerp_sym(2.0, 6.0, 0.5) == 4.0);
    static_assert(qlerp_asym(2.0f, 6.0f, 0.5f) == 4.0f);
    static_assert(qlerp_asym(2.0, 6.0, 0.5) == 4.0);
}

TEST(math, qlerp_common)
{
    test_qlerp_common<float>();
    test_qlerp_common<double>();
}

TEST(math, qlerp_sym)
{
    test_qlerp_sym<float>();
    test_qlerp_sym<double>();
}

TEST(math, qlerp_asym)
{
    test_qlerp_asym<float>();
    test_qlerp_asym<double>();
}

namespace
{
template<class T>
void test_qmidpoint()
{
    // Simple values.
    EXPECT_EQ(qmidpoint(T(2), T(6)), T(4));
    EXPECT_EQ(qmidpoint(T(6), T(2)), T(4));
    EXPECT_EQ(qmidpoint(T(-3), T(3)), T(0));
    EXPECT_EQ(qmidpoint(T(1), T(2)), T(1.5));
    EXPECT_EQ(qmidpoint(T(5), T(5)), T(5));

    // Bit-identical to std::midpoint in the normal range, and exactly symmetric.
    for (auto [a, b] : random_ab_pairs<T>(10000)) {
        EXPECT_EQ(qmidpoint(a, b), std::midpoint(a, b));
        EXPECT_EQ(qmidpoint(a, b), qmidpoint(b, a));
    }

    // Documented limitation: overflows where std::midpoint doesn't.
    constexpr auto max = std::numeric_limits<T>::max();
    EXPECT_EQ(std::midpoint(max, max), max);
    EXPECT_EQ(qmidpoint(max, max), std::numeric_limits<T>::infinity());
    EXPECT_EQ(qmidpoint(max / 2, max / 2), max / 2); // Fine up to max / 2.
}
} // namespace

TEST(math, qmidpoint_constexpr)
{
    static_assert(qmidpoint(2.0f, 6.0f) == 4.0f);
    static_assert(qmidpoint(2.0, 6.0) == 4.0);
    static_assert(std::is_same_v<decltype(qmidpoint(1.0f, 2.0f)), float>);
    static_assert(std::is_same_v<decltype(qmidpoint(1.0, 2.0)), double>);
}

TEST(math, qmidpoint)
{
    test_qmidpoint<float>();
    test_qmidpoint<double>();
    test_qmidpoint<long double>();
}
