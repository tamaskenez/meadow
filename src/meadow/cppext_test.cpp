#include "meadow/cppext.h"

#include <gtest/gtest.h>

#include <cerrno>
#include <cstdio>
#include <list>

TEST(cppext, ifloor)
{
    static_assert(std::is_same_v<decltype(ifloor<uint16_t>(0.0)), uint16_t>);
    EXPECT_EQ(ifloor<int>(-1.1), -2);
    EXPECT_EQ(ifloor<int>(-1.0), -1);
    EXPECT_EQ(ifloor<int>(-0.9), -1);
    EXPECT_EQ(ifloor<int>(-0.5), -1);
    EXPECT_EQ(ifloor<int>(-0.1), -1);
    EXPECT_EQ(ifloor<int>(0.0), 0);
    EXPECT_EQ(ifloor<int>(0.1), 0);
    EXPECT_EQ(ifloor<int>(0.5), 0);
    EXPECT_EQ(ifloor<int>(0.9), 0);
    EXPECT_EQ(ifloor<int>(1.0), 1);
    EXPECT_EQ(ifloor<int>(1.1), 1);
}

TEST(cppext, iround)
{
    static_assert(std::is_same_v<decltype(iround<uint16_t>(0.0)), uint16_t>);
    EXPECT_EQ(iround<int>(-1.1), -1);
    EXPECT_EQ(iround<int>(-1.0), -1);
    EXPECT_EQ(iround<int>(-0.9), -1);
    EXPECT_EQ(iround<int>(-0.5), -1);
    EXPECT_EQ(iround<int>(-0.1), 0);
    EXPECT_EQ(iround<int>(0.0), 0);
    EXPECT_EQ(iround<int>(0.1), 0);
    EXPECT_EQ(iround<int>(0.5), 1);
    EXPECT_EQ(iround<int>(0.9), 1);
    EXPECT_EQ(iround<int>(1.0), 1);
    EXPECT_EQ(iround<int>(1.1), 1);
}

TEST(cppext, iceil)
{
    static_assert(std::is_same_v<decltype(iceil<uint16_t>(0.0)), uint16_t>);
    EXPECT_EQ(iceil<int>(-1.1), -1);
    EXPECT_EQ(iceil<int>(-1.0), -1);
    EXPECT_EQ(iceil<int>(-0.9), 0);
    EXPECT_EQ(iceil<int>(-0.5), 0);
    EXPECT_EQ(iceil<int>(-0.1), 0);
    EXPECT_EQ(iceil<int>(0.0), 0);
    EXPECT_EQ(iceil<int>(0.1), 1);
    EXPECT_EQ(iceil<int>(0.5), 1);
    EXPECT_EQ(iceil<int>(0.9), 1);
    EXPECT_EQ(iceil<int>(1.0), 1);
    EXPECT_EQ(iceil<int>(1.1), 2);
}

TEST(cppext, ifloor_iround_iceil_more)
{
    // Float argument, unsigned and 64-bit results.
    static_assert(std::is_same_v<decltype(ifloor<int64_t>(0.0f)), int64_t>);
    EXPECT_EQ(ifloor<int>(2.7f), 2);
    EXPECT_EQ(iround<int>(2.5f), 3);
    EXPECT_EQ(iceil<int>(2.1f), 3);
    EXPECT_EQ(ifloor<unsigned>(3.9), 3u);
    EXPECT_EQ(iround<uint8_t>(-0.4), 0); // round(-0.4) == -0.0, still in range
    EXPECT_EQ(iceil<uint8_t>(-0.9), 0);

    // Rounding is half away from zero.
    EXPECT_EQ(iround<int>(-2.5), -3);
    EXPECT_EQ(iround<int>(2.5), 3);

    // Values at the edge of the result range.
    EXPECT_EQ(ifloor<int8_t>(127.9), 127);
    EXPECT_EQ(iceil<int8_t>(-128.9), -128);
    EXPECT_EQ(ifloor<uint8_t>(255.5), 255);
    EXPECT_EQ(ifloor<int64_t>(-0x1p63), std::numeric_limits<int64_t>::min());
    EXPECT_EQ(ifloor<int64_t>(std::nextafter(0x1p63, 0.0)), int64_t{0x7FFF'FFFF'FFFF'FC00});
    EXPECT_EQ(ifloor<int32_t>(std::nextafter(0x1p31f, 0.0f)), 0x7FFF'FF80);
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(cppext, ifloor_iround_iceil_out_of_range_asserts)
{
    EXPECT_DEATH((void)ifloor<int8_t>(128.0), "");
    EXPECT_DEATH((void)iceil<int8_t>(127.1), "");
    EXPECT_DEATH((void)iround<uint8_t>(-0.5), "");
    EXPECT_DEATH((void)ifloor<int>(std::numeric_limits<double>::quiet_NaN()), "");
    EXPECT_DEATH((void)ifloor<int>(std::numeric_limits<double>::infinity()), "");
    // max() of these types rounds up to 2^63 / 2^31 / 2^64 in the floating point type.
    EXPECT_DEATH((void)ifloor<int64_t>(0x1p63), "");
    EXPECT_DEATH((void)ifloor<int32_t>(0x1p31f), "");
    EXPECT_DEATH((void)ifloor<uint64_t>(0x1p64), "");
}
#endif

TEST(cppext, try_ifloor_iround_iceil)
{
    static_assert(std::is_same_v<decltype(try_ifloor<uint16_t>(0.0)), std::optional<uint16_t>>);
    static_assert(std::is_same_v<decltype(try_iround<int64_t>(0.0f)), std::optional<int64_t>>);
    static_assert(std::is_same_v<decltype(try_iceil<int8_t>(0.0)), std::optional<int8_t>>);

    // Same rounding as ifloor/iround/iceil.
    for (double x : {-2.5, -1.1, -1.0, -0.5, -0.1, 0.0, 0.1, 0.5, 1.0, 1.1, 2.5}) {
        EXPECT_EQ(try_ifloor<int>(x), ifloor<int>(x)) << x;
        EXPECT_EQ(try_iround<int>(x), iround<int>(x)) << x;
        EXPECT_EQ(try_iceil<int>(x), iceil<int>(x)) << x;
    }
    EXPECT_EQ(try_iround<int>(2.5f), 3);

    // The range is checked after rounding.
    EXPECT_EQ(try_ifloor<int8_t>(127.9), 127);
    EXPECT_EQ(try_iceil<int8_t>(127.9), std::nullopt);
    EXPECT_EQ(try_iround<int8_t>(127.4), 127);
    EXPECT_EQ(try_iround<int8_t>(127.5), std::nullopt);
    EXPECT_EQ(try_iceil<int8_t>(-128.9), -128);
    EXPECT_EQ(try_ifloor<int8_t>(-128.1), std::nullopt);
    EXPECT_EQ(try_iround<uint8_t>(-0.4), 0);
    EXPECT_EQ(try_iround<uint8_t>(-0.5), std::nullopt);
    EXPECT_EQ(try_ifloor<uint8_t>(-0.1), std::nullopt);
    EXPECT_EQ(try_iceil<uint8_t>(-0.9), 0);
    EXPECT_EQ(try_ifloor<uint8_t>(255.9), 255);
    EXPECT_EQ(try_iceil<uint8_t>(255.1), std::nullopt);

    // NaN and infinities.
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    constexpr double inf = std::numeric_limits<double>::infinity();
    EXPECT_EQ(try_ifloor<int>(nan), std::nullopt);
    EXPECT_EQ(try_iround<int>(nan), std::nullopt);
    EXPECT_EQ(try_iceil<int>(nan), std::nullopt);
    EXPECT_EQ(try_ifloor<int64_t>(inf), std::nullopt);
    EXPECT_EQ(try_iround<int64_t>(-inf), std::nullopt);
    EXPECT_EQ(try_iceil<uint64_t>(inf), std::nullopt);

    // Types whose max() is not representable in the floating point type: max() rounds up to 2^N, which must be
    // rejected.
    EXPECT_EQ(try_ifloor<int64_t>(0x1p63), std::nullopt);
    EXPECT_EQ(try_ifloor<int64_t>(std::nextafter(0x1p63, 0.0)), int64_t{0x7FFF'FFFF'FFFF'FC00});
    EXPECT_EQ(try_ifloor<int64_t>(-0x1p63), std::numeric_limits<int64_t>::min());
    EXPECT_EQ(try_ifloor<int64_t>(std::nextafter(-0x1p63, -inf)), std::nullopt);
    EXPECT_EQ(try_ifloor<uint64_t>(0x1p64), std::nullopt);
    EXPECT_EQ(try_ifloor<uint64_t>(std::nextafter(0x1p64, 0.0)), uint64_t{0xFFFF'FFFF'FFFF'F800});
    EXPECT_EQ(try_ifloor<int32_t>(0x1p31f), std::nullopt);
    EXPECT_EQ(try_ifloor<int32_t>(std::nextafter(0x1p31f, 0.0f)), 0x7FFF'FF80);
    EXPECT_EQ(try_ifloor<int32_t>(-0x1p31f), std::numeric_limits<int32_t>::min());
    EXPECT_EQ(try_ifloor<uint32_t>(0x1p32f), std::nullopt);
    // Here max() is exact in double.
    EXPECT_EQ(try_ifloor<int32_t>(2147483647.0), std::numeric_limits<int32_t>::max());
    EXPECT_EQ(try_ifloor<int32_t>(2147483648.0), std::nullopt);
}

TEST(cppext, iicast)
{
    static_assert(std::is_same_v<decltype(iicast<uint16_t>(int8_t(0))), uint16_t>);
    EXPECT_EQ(iicast<uint8_t>(255), uint8_t(255));
    EXPECT_EQ(iicast<int8_t>(-128), int8_t(-128));
    EXPECT_EQ(iicast<int64_t>(-1), int64_t{-1});
    EXPECT_EQ(iicast<uint64_t>(std::numeric_limits<int64_t>::max()), uint64_t{0x7FFF'FFFF'FFFF'FFFF});
    EXPECT_EQ(iicast<int32_t>(uint64_t{0x7FFF'FFFF}), std::numeric_limits<int32_t>::max());
    EXPECT_EQ(iicast<size_t>(ptrdiff_t{42}), size_t{42});
    static_assert(iicast<int>(uint8_t{200}) == 200);
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(cppext, iicast_out_of_range_asserts)
{
    EXPECT_DEATH((void)iicast<uint8_t>(256), "");
    EXPECT_DEATH((void)iicast<uint32_t>(-1), "");
    EXPECT_DEATH((void)iicast<int8_t>(uint8_t{128}), "");
    EXPECT_DEATH((void)iicast<int64_t>(std::numeric_limits<uint64_t>::max()), "");
}
#endif

TEST(cppext, ffcast)
{
    static_assert(std::is_same_v<decltype(ffcast<float>(0.0)), float>);
    static_assert(std::is_same_v<decltype(ffcast<double>(0.0f)), double>);
    static_assert(std::is_same_v<decltype(ffcast<long double>(0.0)), long double>);
    EXPECT_EQ(ffcast<double>(0.5f), 0.5);
    EXPECT_EQ(ffcast<float>(0.25), 0.25f);
    EXPECT_EQ(ffcast<float>(0.1), 0.1f); // Rounds to nearest.
    EXPECT_TRUE(std::isinf(ffcast<float>(1e300)));
    EXPECT_TRUE(std::isnan(ffcast<float>(std::numeric_limits<double>::quiet_NaN())));
    static_assert(ffcast<double>(1.5f) == 1.5);
}

TEST(cppext, ifcast)
{
    static_assert(std::is_same_v<decltype(ifcast<double>(0)), double>);
    static_assert(std::is_same_v<decltype(ifcast<float>(uint64_t{0})), float>);
    EXPECT_EQ(ifcast<double>(-3), -3.0);
    EXPECT_EQ(ifcast<float>(size_t{7}), 7.0f);
    EXPECT_EQ(ifcast<double>(int64_t{1} << 53), 0x1p53);
    EXPECT_EQ(ifcast<double>(std::numeric_limits<int64_t>::min()), -0x1p63);
    EXPECT_EQ(ifcast<double>(std::numeric_limits<uint64_t>::max()), 0x1p64); // Rounds to nearest.
    EXPECT_EQ(ifcast<float>(16777217), 16777216.0f);
    static_assert(ifcast<double>(2) == 2.0);
}

namespace
{
template<class T>
concept can_uscast = requires(T x) { uscast(x); };
template<class T>
concept can_sucast = requires(T x) { sucast(x); };
template<class T>
concept can_scast = requires(T x) { scast(x); };
template<class T>
concept can_ucast = requires(T x) { ucast(x); };
} // namespace

TEST(cppext, uscast)
{
    static_assert(std::is_same_v<decltype(uscast(uint8_t{0})), int8_t>);
    static_assert(std::is_same_v<decltype(uscast(0u)), int>);
    static_assert(std::is_same_v<decltype(uscast(size_t{0})), std::make_signed_t<size_t>>);
    static_assert(can_uscast<unsigned>);
    static_assert(!can_uscast<int>);
    static_assert(!can_uscast<double>);
    EXPECT_EQ(uscast(0u), 0);
    EXPECT_EQ(uscast(uint8_t{127}), int8_t{127});
    EXPECT_EQ(uscast(uint64_t{0x7FFF'FFFF'FFFF'FFFF}), std::numeric_limits<int64_t>::max());
    static_assert(uscast(5u) == 5);
}

TEST(cppext, sucast)
{
    static_assert(std::is_same_v<decltype(sucast(int8_t{0})), uint8_t>);
    static_assert(std::is_same_v<decltype(sucast(0)), unsigned>);
    static_assert(std::is_same_v<decltype(sucast(ptrdiff_t{0})), std::make_unsigned_t<ptrdiff_t>>);
    static_assert(can_sucast<int>);
    static_assert(!can_sucast<unsigned>);
    static_assert(!can_sucast<double>);
    EXPECT_EQ(sucast(0), 0u);
    EXPECT_EQ(sucast(int8_t{127}), uint8_t{127});
    EXPECT_EQ(sucast(std::numeric_limits<int64_t>::max()), uint64_t{0x7FFF'FFFF'FFFF'FFFF});
    static_assert(sucast(5) == 5u);
}

TEST(cppext, scast)
{
    // Accepts both signed and unsigned arguments, the result is always the signed type of the same size.
    static_assert(std::is_same_v<decltype(scast(uint16_t{0})), int16_t>);
    static_assert(std::is_same_v<decltype(scast(int16_t{0})), int16_t>);
    static_assert(std::is_same_v<decltype(scast(size_t{0})), std::make_signed_t<size_t>>);
    static_assert(can_scast<int> && can_scast<unsigned>);
    static_assert(!can_scast<double>);
    EXPECT_EQ(scast(-5), -5);
    EXPECT_EQ(scast(std::numeric_limits<int8_t>::min()), std::numeric_limits<int8_t>::min());
    EXPECT_EQ(scast(uint8_t{127}), int8_t{127});
    EXPECT_EQ(scast(uint64_t{0x7FFF'FFFF'FFFF'FFFF}), std::numeric_limits<int64_t>::max());
    static_assert(scast(5u) == 5);
}

TEST(cppext, ucast)
{
    // Accepts both signed and unsigned arguments, the result is always the unsigned type of the same size.
    static_assert(std::is_same_v<decltype(ucast(int16_t{0})), uint16_t>);
    static_assert(std::is_same_v<decltype(ucast(uint16_t{0})), uint16_t>);
    static_assert(std::is_same_v<decltype(ucast(ptrdiff_t{0})), std::make_unsigned_t<ptrdiff_t>>);
    static_assert(can_ucast<int> && can_ucast<unsigned>);
    static_assert(!can_ucast<double>);
    EXPECT_EQ(ucast(5), 5u);
    EXPECT_EQ(ucast(std::numeric_limits<uint8_t>::max()), std::numeric_limits<uint8_t>::max());
    EXPECT_EQ(ucast(int8_t{127}), uint8_t{127});
    EXPECT_EQ(ucast(std::numeric_limits<int64_t>::max()), uint64_t{0x7FFF'FFFF'FFFF'FFFF});
    static_assert(ucast(5) == 5u);
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(cppext, signedness_casts_out_of_range_assert)
{
    EXPECT_DEATH((void)uscast(uint8_t{128}), "");
    EXPECT_DEATH((void)uscast(std::numeric_limits<uint64_t>::max()), "");
    EXPECT_DEATH((void)sucast(-1), "");
    EXPECT_DEATH((void)sucast(std::numeric_limits<int64_t>::min()), "");
    EXPECT_DEATH((void)scast(std::numeric_limits<unsigned>::max()), "");
    EXPECT_DEATH((void)ucast(int8_t{-1}), "");
}
#endif

TEST(cppext, div_dbl)
{
    static_assert(std::is_same_v<decltype(div_dbl(1, 2)), double>);
    static_assert(std::is_same_v<decltype(div_dbl(1.0f, 2.0f)), double>);

    // No integer division.
    EXPECT_EQ(div_dbl(1, 2), 0.5);
    EXPECT_EQ(div_dbl(7, 2), 3.5);
    EXPECT_EQ(div_dbl(-7, 2), -3.5);
    EXPECT_EQ(div_dbl(6, 3), 2.0);
    EXPECT_EQ(div_dbl(0, 5), 0.0);

    // Mixed types.
    EXPECT_EQ(div_dbl(size_t{3}, 4), 0.75);
    EXPECT_EQ(div_dbl(int8_t{-1}, uint8_t{4}), -0.25);
    EXPECT_EQ(div_dbl(1, 4.0f), 0.25);
    EXPECT_EQ(div_dbl(1.5, 3), 0.5);

    // Unsigned operands are not wrapped or mixed with signed arithmetic.
    EXPECT_EQ(div_dbl(-6, 3u), -2.0);
    EXPECT_EQ(div_dbl(3u, -6), -0.5);

    // Division is done in double precision, even for float operands.
    EXPECT_EQ(div_dbl(1.0f, 3), 1.0 / 3.0);
    EXPECT_EQ(div_dbl(1, 3), 1.0 / 3.0);

    // Large 64-bit values.
    EXPECT_EQ(div_dbl(int64_t{1} << 52, int64_t{1} << 51), 2.0);
    EXPECT_EQ(div_dbl(std::numeric_limits<uint64_t>::max(), 2.0), 0x1p63);

    // Division by zero follows IEEE semantics.
    EXPECT_EQ(div_dbl(1, 0), std::numeric_limits<double>::infinity());
    EXPECT_EQ(div_dbl(-1, 0), -std::numeric_limits<double>::infinity());
    EXPECT_TRUE(std::isnan(div_dbl(0, 0)));
}

TEST(cppext, HOLDS)
{
    std::variant<int, string> v = 3;
    EXPECT_TRUE(HOLDS(v, int));
    EXPECT_FALSE(HOLDS(v, string));
    v = "x";
    EXPECT_FALSE(HOLDS(v, int));
    EXPECT_TRUE(HOLDS(v, string));
    // Works on const variants and in constant expressions.
    const std::variant<int, string> cv = string("y");
    EXPECT_TRUE(HOLDS(cv, string));
    static_assert(HOLDS((std::variant<int, double>(1.0)), double));
}

namespace
{
void expect_same_span(span<int> a, span<int> b)
{
    EXPECT_EQ(a.size(), b.size());
    if (!a.empty()) {
        EXPECT_EQ(a.data(), b.data());
    }
}
} // namespace

TEST(cppext, remove_prefix)
{
    vector<int> xs = {12, 34, 54};
    const auto s0 = span(BEGIN_END(xs));
    for (size_t i = 0; i <= 3; ++i) {
        auto s1 = s0;
        remove_prefix(s1, i);
        expect_same_span(s0.subspan(i, 3 - i), s1);
    }
}

TEST(cppext, remove_postfix)
{
    vector<int> xs = {12, 34, 54};
    const auto s0 = span(BEGIN_END(xs));
    for (size_t i = 0; i <= 3; ++i) {
        auto s1 = s0;
        remove_postfix(s1, i);
        expect_same_span(s0.subspan(0, 3 - i), s1);
    }
}

template<class X, class Y>
void test_signed_subtract_2()
{
    const auto x_min = std::numeric_limits<X>::min();
    const auto x_max = std::numeric_limits<X>::max();
    const auto y_min = std::numeric_limits<Y>::min();
    const auto y_max = std::numeric_limits<Y>::max();
    ASSERT_EQ(signed_subtract(x_min, y_max), iicast<int64_t>(x_min) - iicast<int64_t>(y_max));
    ASSERT_EQ(signed_subtract(x_max, y_min), iicast<int64_t>(x_max) - iicast<int64_t>(y_min));
}

template<class X>
void test_signed_subtract_1()
{
    test_signed_subtract_2<X, uint8_t>();
    test_signed_subtract_2<X, uint16_t>();
    test_signed_subtract_2<X, uint32_t>();
    test_signed_subtract_2<X, int8_t>();
    test_signed_subtract_2<X, int16_t>();
    test_signed_subtract_2<X, int32_t>();
}

TEST(cppext, signed_subtract)
{
    test_signed_subtract_1<uint8_t>();
    test_signed_subtract_1<uint16_t>();
    test_signed_subtract_1<uint32_t>();
    test_signed_subtract_1<int8_t>();
    test_signed_subtract_1<int16_t>();
    test_signed_subtract_1<int32_t>();

    ASSERT_EQ(signed_subtract(uint64_t(3), uint64_t(2)), 1);
    ASSERT_EQ(signed_subtract(uint64_t(2), uint64_t(3)), -1);
}

TEST(cppext, PP_CAT)
{
    // Basic token concatenation
    constexpr int foobar = 42;
    static_assert(MEADOW_PP_CAT(foo, bar) == 42);

    // Numeric tokens
    static_assert(MEADOW_PP_CAT(1, 2) == 12);

    // Macro arguments are expanded before concatenation
#define PP_CAT_TEST_A foo
#define PP_CAT_TEST_B bar
    static_assert(MEADOW_PP_CAT(PP_CAT_TEST_A, PP_CAT_TEST_B) == 42);
#undef PP_CAT_TEST_A
#undef PP_CAT_TEST_B
}

TEST(cppext, PP_STRINGIZE)
{
    // Basic stringization
    static_assert(std::string_view(MEADOW_PP_STRINGIZE(hello)) == "hello");

    // Macro arguments are expanded before stringization
#define PP_STRINGIZE_TEST_A hello
    static_assert(std::string_view(MEADOW_PP_STRINGIZE(PP_STRINGIZE_TEST_A)) == "hello");
#undef PP_STRINGIZE_TEST_A
}

TEST(cppext, indices_of)
{
    const vector<int> xs = {10, 20, 30};
    static_assert(std::is_same_v<ra::range_value_t<decltype(indices_of(xs))>, size_t>);
    vector<size_t> ks;
    for (auto k : indices_of(xs)) {
        ks.push_back(k);
    }
    EXPECT_EQ(ks, (vector<size_t>{0, 1, 2}));
    EXPECT_EQ(ra::size(indices_of(xs)), xs.size());

    // Empty range.
    EXPECT_TRUE(indices_of(vector<int>{}).empty());

    // Index type follows the range's size type.
    const auto iv = vi::iota(5, 8);
    using iv_size_t = decltype(ra::size(iv));
    static_assert(std::is_same_v<ra::range_value_t<decltype(indices_of(iv))>, iv_size_t>);
    EXPECT_TRUE(ra::equal(indices_of(iv), vector<iv_size_t>{0, 1, 2}));

    // Other sized ranges.
    constexpr std::array<int, 4> arr{};
    EXPECT_EQ(ra::size(indices_of(arr)), 4u);
    int c_arr[2] = {};
    EXPECT_EQ(ra::size(indices_of(c_arr)), 2u);
    EXPECT_EQ(ra::size(indices_of(std::span(xs).subspan(1))), 2u);
}

TEST(cppext, enumerate)
{
    vector<string> xs = {"a", "b", "c"};
    vector<pair<size_t, string>> result;
    for (auto [i, x] : vi::enumerate(xs)) {
        result.emplace_back(iicast<size_t>(i), x);
    }
    EXPECT_EQ(
      result,
      (vector<pair<size_t, string>>{
        {0, "a"},
        {1, "b"},
        {2, "c"}
    })
    );

    // Elements are references into the underlying range.
    for (auto [i, x] : vi::enumerate(xs)) {
        x += std::to_string(i);
    }
    EXPECT_EQ(xs, (vector<string>{"a0", "b1", "c2"}));

    // Const range.
    const vector<int> cxs = {5, 6};
    for (auto [i, x] : vi::enumerate(cxs)) {
        static_assert(std::is_same_v<decltype(x), const int&>);
        EXPECT_EQ(x, cxs[iicast<size_t>(i)]);
    }

    // Empty range.
    EXPECT_TRUE(vi::enumerate(vector<int>{}).empty());

    // Rvalue range is owned by the view.
    auto owning = vi::enumerate(vector<int>{7, 8, 9});
    int sum = 0;
    for (auto [i, x] : owning) {
        sum += iicast<int>(i) * x;
    }
    EXPECT_EQ(sum, 0 * 7 + 1 * 8 + 2 * 9);

    // Composes with other views.
    auto evens = vi::enumerate(vector<int>{3, 4, 5, 6}) | vi::filter([](const auto& p) {
                     return std::get<0>(p) % 2 == 0;
                 })
               | vi::transform([](const auto& p) {
                     return std::get<1>(p);
                 });
    EXPECT_TRUE(ra::equal(evens, vector<int>{3, 5}));
}

TEST(cppext, enumerate_index_type)
{
    // Index is the range's difference type, as in std::views::enumerate.
    vector<int> xs = {1, 2};
    using E = decltype(vi::enumerate(xs));
    static_assert(std::is_same_v<std::tuple_element_t<0, ra::range_value_t<E>>, ptrdiff_t>);
    static_assert(std::is_same_v<std::tuple_element_t<0, ra::range_reference_t<E>>, ptrdiff_t>);

    using E8 = decltype(vi::enumerate(vi::iota(int8_t{0}, int8_t{3})));
    static_assert(std::is_same_v<
                  std::tuple_element_t<0, ra::range_value_t<E8>>,
                  ra::range_difference_t<decltype(vi::iota(int8_t{0}, int8_t{3}))>>);
}

TEST(cppext, enumerate_sized_common)
{
    vector<int> xs = {7, 8, 9};
    auto e = vi::enumerate(xs);
    static_assert(ra::sized_range<decltype(e)>);
    static_assert(ra::common_range<decltype(e)>);
    static_assert(ra::random_access_range<decltype(e)>);
    EXPECT_EQ(ra::size(e), xs.size());
    EXPECT_EQ(ra::size(vi::enumerate(vector<int>{})), 0u);

    // Common range: usable with iterator-pair constructors.
    const vector<std::tuple<ptrdiff_t, int>> v(e.begin(), e.end());
    EXPECT_EQ(
      v,
      (vector<std::tuple<ptrdiff_t, int>>{
        {0, 7},
        {1, 8},
        {2, 9}
    })
    );
    EXPECT_EQ(std::get<0>(*(e.end() - 1)), 2);

    // Unsized ranges still work.
    auto filtered = xs | vi::filter([](int x) {
                        return x != 8;
                    });
    auto ef = vi::enumerate(filtered);
    static_assert(!ra::sized_range<decltype(ef)>);
    vector<pair<ptrdiff_t, int>> result;
    for (auto [i, x] : ef) {
        result.emplace_back(i, x);
    }
    EXPECT_EQ(
      result,
      (vector<pair<ptrdiff_t, int>>{
        {0, 7},
        {1, 9}
    })
    );
}

namespace
{
std::expected<int, string> parse_positive(int x)
{
    if (x > 0) {
        return x;
    }
    return std::unexpected("not positive: " + std::to_string(x));
}

std::expected<void, string> check_positive(int x)
{
    if (x > 0) {
        return {};
    }
    return std::unexpected("not positive: " + std::to_string(x));
}

std::expected<std::unique_ptr<int>, string> make_ptr(int x)
{
    if (x > 0) {
        return std::make_unique<int>(x);
    }
    return std::unexpected("no ptr");
}

// Move-only error type.
struct MoveOnlyError {
    std::unique_ptr<string> message;
};

std::expected<int, MoveOnlyError> move_only_error(int x)
{
    if (x > 0) {
        return x;
    }
    return std::unexpected(MoveOnlyError{std::make_unique<string>("move-only")});
}
} // namespace

TEST(cppext, TRY_OR_RUNTIME_ERROR)
{
    static_assert(std::is_same_v<decltype(TRY_OR_RUNTIME_ERROR(parse_positive(1))), int>);
    static_assert(std::is_same_v<decltype(TRY_OR_RUNTIME_ERROR(check_positive(1))), void>);

    EXPECT_EQ(TRY_OR_RUNTIME_ERROR(parse_positive(3)), 3);
    // Move-only value.
    const std::unique_ptr<int> p = TRY_OR_RUNTIME_ERROR(make_ptr(4));
    ASSERT_TRUE(p);
    EXPECT_EQ(*p, 4);
    // Lvalue argument is copied.
    const std::expected<int, string> e = 5;
    EXPECT_EQ(TRY_OR_RUNTIME_ERROR(e), 5);
    EXPECT_TRUE(e.has_value());

    // The exception carries the error message.
    try {
        (void)TRY_OR_RUNTIME_ERROR(parse_positive(-1));
        ADD_FAILURE() << "no exception";
    } catch (const std::runtime_error& ex) {
        EXPECT_STREQ(ex.what(), "not positive: -1");
    }
    EXPECT_THROW((void)TRY_OR_RUNTIME_ERROR(make_ptr(0)), std::runtime_error);

    // void specialization.
    EXPECT_NO_THROW(TRY_OR_RUNTIME_ERROR(check_positive(1)));
    try {
        TRY_OR_RUNTIME_ERROR(check_positive(0));
        ADD_FAILURE() << "no exception";
    } catch (const std::runtime_error& ex) {
        EXPECT_STREQ(ex.what(), "not positive: 0");
    }
}

#if MEADOW_HAS_ABSL == 1
TEST(cppext, TRY_OR_FAIL)
{
    static_assert(std::is_same_v<decltype(TRY_OR_FAIL(parse_positive(1))), int>);
    static_assert(std::is_same_v<decltype(TRY_OR_FAIL(check_positive(1))), void>);

    EXPECT_EQ(TRY_OR_FAIL(parse_positive(3)), 3);
    const std::unique_ptr<int> p = TRY_OR_FAIL(make_ptr(4));
    ASSERT_TRUE(p);
    EXPECT_EQ(*p, 4);
    TRY_OR_FAIL(check_positive(1));
}

  #if GTEST_HAS_DEATH_TEST
TEST(cppext, TRY_OR_FAIL_dies_with_error_message)
{
    // LOG(FATAL) aborts in release builds too.
    EXPECT_DEATH((void)TRY_OR_FAIL(parse_positive(-1)), "not positive: -1");
    EXPECT_DEATH((void)TRY_OR_FAIL(make_ptr(0)), "no ptr");
    EXPECT_DEATH(TRY_OR_FAIL(check_positive(-2)), "not positive: -2");
}
  #endif
#endif

namespace
{
// Returns the sum of a and b, the failing check's error otherwise. `steps` counts the statements reached.
std::expected<int, string> try_or_return_unexpected(int a, int b, int& steps)
{
    TRY_OR_RETURN_UNEXPECTED(check_positive(a));
    ++steps;
    TRY_OR_RETURN_UNEXPECTED(parse_positive(b)); // The value is discarded.
    ++steps;
    return a + b;
}

// Can be used as a single statement.
std::expected<string, string> try_or_return_unexpected_single_statement(bool check, int x)
{
    if (check)
        TRY_OR_RETURN_UNEXPECTED(check_positive(x));
    else
        return "unchecked";
    return "checked";
}

// The error is moved into the result, which may have a different value type and a convertible error type.
std::expected<string, string> try_or_return_unexpected_convert(int x)
{
    TRY_OR_RETURN_UNEXPECTED((x > 0 ? std::expected<double, const char*>(1.0) : std::unexpected("converted")));
    return "ok";
}

std::expected<void, MoveOnlyError> try_or_return_unexpected_move_only(int x)
{
    TRY_OR_RETURN_UNEXPECTED(move_only_error(x));
    return {};
}
} // namespace

TEST(cppext, TRY_OR_RETURN_UNEXPECTED)
{
    int steps = 0;
    EXPECT_EQ(try_or_return_unexpected(1, 2, steps), 3);
    EXPECT_EQ(steps, 2);

    steps = 0;
    EXPECT_EQ(try_or_return_unexpected(-1, 2, steps), std::unexpected("not positive: -1"));
    EXPECT_EQ(steps, 0);

    steps = 0;
    EXPECT_EQ(try_or_return_unexpected(1, -2, steps), std::unexpected("not positive: -2"));
    EXPECT_EQ(steps, 1);

    EXPECT_EQ(try_or_return_unexpected_single_statement(true, 1), "checked");
    EXPECT_EQ(try_or_return_unexpected_single_statement(true, 0), std::unexpected("not positive: 0"));
    EXPECT_EQ(try_or_return_unexpected_single_statement(false, 0), "unchecked");

    EXPECT_EQ(try_or_return_unexpected_convert(1), "ok");
    EXPECT_EQ(try_or_return_unexpected_convert(0), std::unexpected("converted"));

    EXPECT_TRUE(try_or_return_unexpected_move_only(1).has_value());
    auto r = try_or_return_unexpected_move_only(0);
    ASSERT_FALSE(r.has_value());
    ASSERT_TRUE(r.error().message);
    EXPECT_EQ(*r.error().message, "move-only");
}

namespace
{
// Each kind of LHS, several uses in one scope.
std::expected<int, string> try_assign(int a, int b, int c, int& steps)
{
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(auto x, parse_positive(a));
    static_assert(std::is_same_v<decltype(x), int>);
    ++steps;
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(auto&& y, parse_positive(b));
    static_assert(std::is_same_v<decltype(y), int&&>);
    ++steps;
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(const auto& z, parse_positive(c));
    static_assert(std::is_same_v<decltype(z), const int&>);
    ++steps;
    int w = 0;
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(w, parse_positive(a + b + c)); // Existing variable.
    ++steps;
    return x * 1000 + y * 100 + z * 10 + w;
}

std::expected<int, string> try_assign_move_only(int x)
{
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(std::unique_ptr<int> p, make_ptr(x));
    std::unique_ptr<int> q;
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(q, make_ptr(x + 1));
    return *p + *q;
}

// The result's value type is unrelated to the tried one's, the error type is converted.
std::expected<string, string> try_assign_convert(int x)
{
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(
      const double d, (x > 0 ? std::expected<double, const char*>(0.5) : std::unexpected("converted"))
    );
    return std::to_string(d);
}

std::expected<int, MoveOnlyError> try_assign_move_only_error(int x)
{
    TRY_ASSIGN_OR_RETURN_UNEXPECTED(int y, move_only_error(x));
    return y + 1;
}
} // namespace

TEST(cppext, TRY_ASSIGN_OR_RETURN_UNEXPECTED)
{
    int steps = 0;
    EXPECT_EQ(try_assign(1, 2, 3, steps), 1236);
    EXPECT_EQ(steps, 4);

    // Returns at the first error, the later expressions are not evaluated.
    steps = 0;
    EXPECT_EQ(try_assign(-1, 2, 3, steps), std::unexpected("not positive: -1"));
    EXPECT_EQ(steps, 0);
    steps = 0;
    EXPECT_EQ(try_assign(1, -2, 3, steps), std::unexpected("not positive: -2"));
    EXPECT_EQ(steps, 1);
    steps = 0;
    EXPECT_EQ(try_assign(1, 2, -3, steps), std::unexpected("not positive: -3"));
    EXPECT_EQ(steps, 2);

    EXPECT_EQ(try_assign_move_only(1), 3);
    EXPECT_EQ(try_assign_move_only(0), std::unexpected("no ptr"));
    EXPECT_EQ(try_assign_move_only(-1), std::unexpected("no ptr")); // First succeeds, second fails.

    EXPECT_EQ(try_assign_convert(1), std::to_string(0.5));
    EXPECT_EQ(try_assign_convert(0), std::unexpected("converted"));

    EXPECT_EQ(try_assign_move_only_error(1), 2);
    auto r = try_assign_move_only_error(0);
    ASSERT_FALSE(r.has_value());
    ASSERT_TRUE(r.error().message);
    EXPECT_EQ(*r.error().message, "move-only");
}

TEST(cppext, hash_value)
{
    EXPECT_EQ(hash_value(42), std::hash<int>{}(42));
    EXPECT_EQ(hash_value(string("abc")), std::hash<string>{}("abc"));
    // cv-qualified and reference arguments hash like the plain type.
    const int ci = 42;
    const int& rci = ci;
    EXPECT_EQ(hash_value(ci), hash_value(42));
    EXPECT_EQ(hash_value(rci), hash_value(42));
    static_assert(std::is_same_v<decltype(hash_value(1)), size_t>);
    // Pointers hash by address.
    int x = 0;
    EXPECT_EQ(hash_value(&x), std::hash<int*>{}(&x));
    // Note: C arrays and string literals are not supported (`hash_value("abc")` doesn't compile).
}

TEST(cppext, hash_combine)
{
    // The boost::hash_combine formula.
    constexpr size_t k = 0x9e3779b9;
    size_t seed = 0;
    hash_combine(seed, 1);
    size_t expected = hash_value(1) + k;
    EXPECT_EQ(seed, expected);
    hash_combine(seed, string("two"));
    expected ^= hash_value(string("two")) + k + (expected << 6) + (expected >> 2);
    EXPECT_EQ(seed, expected);

    // Order matters.
    size_t s12 = 0;
    hash_combine(s12, 1);
    hash_combine(s12, 2);
    size_t s21 = 0;
    hash_combine(s21, 2);
    hash_combine(s21, 1);
    EXPECT_NE(s12, s21);

    // Combining the same value again changes the seed.
    size_t s11 = 0;
    hash_combine(s11, 1);
    const size_t s1 = s11;
    hash_combine(s11, 1);
    EXPECT_NE(s11, s1);
}

TEST(cppext, hash_range)
{
    const vector<int> xs = {3, 1, 4, 1, 5};
    // Empty range.
    EXPECT_EQ(hash_range(xs.begin(), xs.begin()), 0u);

    // Same as combining the elements one by one, starting from 0.
    size_t expected = 0;
    for (int x : xs) {
        hash_combine(expected, x);
    }
    EXPECT_EQ(hash_range(xs.begin(), xs.end()), expected);

    // Depends only on the element values and order, not on the container.
    const std::list<int> l(xs.begin(), xs.end());
    EXPECT_EQ(hash_range(l.begin(), l.end()), expected);
    const int arr[] = {3, 1, 4, 1, 5};
    EXPECT_EQ(hash_range(std::begin(arr), std::end(arr)), expected);
    EXPECT_NE(hash_range(xs.rbegin(), xs.rend()), expected);

    // The seed overload continues from the given seed.
    for (size_t mid = 0; mid <= xs.size(); ++mid) {
        size_t seed = hash_range(xs.begin(), xs.begin() + iicast<ptrdiff_t>(mid));
        hash_range(seed, xs.begin() + iicast<ptrdiff_t>(mid), xs.end());
        EXPECT_EQ(seed, expected) << mid;
    }
    size_t seed = 123;
    hash_range(seed, xs.begin(), xs.begin());
    EXPECT_EQ(seed, 123u);

    const vector<string> ss = {"a", "b"};
    size_t expected_ss = 0;
    hash_combine(expected_ss, string("a"));
    hash_combine(expected_ss, string("b"));
    EXPECT_EQ(hash_range(ss.begin(), ss.end()), expected_ss);
}

TEST(cppext, hash_pair)
{
    const pair<int, string> p(7, "seven");
    size_t expected = hash_value(7);
    hash_combine(expected, string("seven"));
    EXPECT_EQ((std::hash<pair<int, string>>{}(p)), expected);
    EXPECT_EQ(hash_value(p), expected);
    static_assert(noexcept(std::hash<pair<int, int>>{}(pair<int, int>{})));

    // Order of the members matters.
    EXPECT_NE(hash_value(pair(1, 2)), hash_value(pair(2, 1)));

    // Nested pairs and const members.
    const pair<pair<int, int>, int> nested({1, 2}, 3);
    size_t expected_nested = hash_value(pair(1, 2));
    hash_combine(expected_nested, 3);
    EXPECT_EQ(hash_value(nested), expected_nested);
    EXPECT_EQ((std::hash<pair<const int, int>>{}({1, 2})), hash_value(pair(1, 2)));

    // Usable as a key in unordered containers.
    unordered_set<pair<int, string>> set;
    set.insert({1, "a"});
    set.insert({1, "b"});
    set.insert({1, "a"});
    EXPECT_EQ(set.size(), 2u);
    EXPECT_TRUE(set.contains({1, "b"}));
    EXPECT_FALSE(set.contains({2, "a"}));
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(cppext, remove_prefix_postfix_out_of_range_asserts)
{
    vector<int> xs = {1, 2, 3};
    span<int> s(xs);
    EXPECT_DEATH(remove_prefix(s, 4), "");
    EXPECT_DEATH(remove_postfix(s, 4), "");
    EXPECT_DEATH((void)without_prefix(s, 4), "");
    EXPECT_DEATH((void)without_postfix(s, 4), "");
}
#endif

TEST(cppext, remove_prefix_postfix_const_and_empty)
{
    const vector<int> xs = {12, 34, 54};
    span<const int> s(xs);
    remove_prefix(s, 1);
    remove_postfix(s, 1);
    ASSERT_EQ(s.size(), 1u);
    EXPECT_EQ(s.data(), xs.data() + 1);

    span<int> empty;
    remove_prefix(empty, 0);
    remove_postfix(empty, 0);
    EXPECT_TRUE(empty.empty());
}

TEST(cppext, without_prefix_postfix)
{
    vector<int> xs = {12, 34, 54};
    const span<int> s0(xs);
    static_assert(std::is_same_v<decltype(without_prefix(s0, 0)), span<int>>);
    static_assert(std::is_same_v<decltype(without_postfix(span<const int>(xs), 0)), span<const int>>);
    for (size_t i = 0; i <= 3; ++i) {
        expect_same_span(without_prefix(s0, i), s0.subspan(i));
        expect_same_span(without_postfix(s0, i), s0.subspan(0, 3 - i));
    }
    // The argument is not modified.
    span<int> s = s0;
    auto t = without_prefix(s, 2);
    EXPECT_EQ(s.size(), 3u);
    ASSERT_EQ(t.size(), 1u);
    EXPECT_EQ(t[0], 54);
    // Elements are shared with the original.
    t[0] = 55;
    EXPECT_EQ(xs[2], 55);

    const span<const int> cs(xs);
    EXPECT_TRUE(ra::equal(without_postfix(without_prefix(cs, 1), 1), vector<int>{34}));
}

TEST(cppext, vi_iota)
{
    // The element type is R, independent of the argument types.
    static_assert(std::is_same_v<ra::range_value_t<decltype(vi_iota<int>(size_t{0}, size_t{3}))>, int>);
    static_assert(std::is_same_v<ra::range_value_t<decltype(vi_iota<size_t>(0, 3))>, size_t>);
    static_assert(std::is_same_v<ra::range_value_t<decltype(vi_iota<int64_t>(int8_t{0}, 3u))>, int64_t>);

    EXPECT_TRUE(ra::equal(vi_iota<int>(size_t{0}, size_t{3}), vector<int>{0, 1, 2}));
    EXPECT_TRUE(ra::equal(vi_iota<size_t>(1, 4), vector<size_t>{1, 2, 3}));
    EXPECT_TRUE(ra::equal(vi_iota<int64_t>(int8_t{-2}, 2u), vector<int64_t>{-2, -1, 0, 1}));
    EXPECT_TRUE(vi_iota<int>(5u, 5u).empty());
    EXPECT_EQ(ra::size(vi_iota<int>(0, 10)), 10u);
    // Last valid value of R.
    EXPECT_TRUE(ra::equal(vi_iota<uint8_t>(253, 255), vector<uint8_t>{253, 254}));
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(cppext, vi_iota_out_of_range_asserts)
{
    EXPECT_DEATH((void)vi_iota<uint8_t>(0, 256), "");
    EXPECT_DEATH((void)vi_iota<size_t>(-1, 3), "");
    EXPECT_DEATH((void)vi_iota<int>(0u, std::numeric_limits<unsigned>::max()), "");
}
#endif

TEST(cppext, to_void_ptr)
{
    int x = 0;
    const int cx = 0;
    static_assert(std::is_same_v<decltype(to_void_ptr(&x)), void*>);
    static_assert(std::is_same_v<decltype(to_void_ptr(&cx)), const void*>);
    EXPECT_EQ(to_void_ptr(&x), static_cast<void*>(&x));
    EXPECT_EQ(to_void_ptr(&cx), static_cast<const void*>(&cx));

    // Only the pointee's top-level const matters.
    int* px = &x;
    int* const cpx = &x;
    static_assert(std::is_same_v<decltype(to_void_ptr(&px)), void*>);
    static_assert(std::is_same_v<decltype(to_void_ptr(&cpx)), const void*>);
    const int* pcx = &cx;
    static_assert(std::is_same_v<decltype(to_void_ptr(pcx)), const void*>);

    EXPECT_EQ(to_void_ptr(static_cast<int*>(nullptr)), nullptr);

    // Intended use: formatting pointers, std::format and fmt::format only take void* and const void*.
    // Note: `format`, not `std::format`, which is unavailable for older macOS deployment targets.
    EXPECT_EQ(format("{}", to_void_ptr(&cx)), format("{}", static_cast<const void*>(&cx)));
    // Note: volatile pointees are not supported (`to_void_ptr(volatile int*)` doesn't compile).
}

TEST(cppext, signed_subtract_result_type_and_64_bit)
{
    // 1 and 2 byte arguments give int (the int16_t/int32_t subtraction is promoted), 4 bytes int64_t.
    static_assert(std::is_same_v<decltype(signed_subtract(uint8_t{0}, int8_t{0})), int>);
    static_assert(std::is_same_v<decltype(signed_subtract(uint16_t{0}, int8_t{0})), int>);
    static_assert(std::is_same_v<decltype(signed_subtract(uint32_t{0}, int16_t{0})), int64_t>);
    static_assert(std::is_same_v<decltype(signed_subtract(int32_t{0}, uint32_t{0})), int64_t>);
    static_assert(std::is_same_v<decltype(signed_subtract(uint64_t{0}, int8_t{0})), int64_t>);
    static_assert(std::is_same_v<decltype(signed_subtract(int8_t{0}, int64_t{0})), int64_t>);

    constexpr int64_t i64_min = std::numeric_limits<int64_t>::min();
    constexpr int64_t i64_max = std::numeric_limits<int64_t>::max();
    EXPECT_EQ(signed_subtract(i64_max, int64_t{0}), i64_max);
    EXPECT_EQ(signed_subtract(int64_t{-1}, i64_max), i64_min);
    EXPECT_EQ(signed_subtract(int64_t{0}, i64_min + 1), i64_max);
    EXPECT_EQ(signed_subtract(i64_min, i64_min), 0);
    EXPECT_EQ(signed_subtract(i64_max, i64_max), 0);
    EXPECT_EQ(signed_subtract(int64_t{-1}, i64_min), i64_max);
    EXPECT_EQ(signed_subtract(uint64_t{i64_max}, uint64_t{0}), i64_max);
    EXPECT_EQ(signed_subtract(uint64_t{0}, uint64_t{i64_max}), -i64_max);

    // 64-bit mixed with smaller types.
    EXPECT_EQ(signed_subtract(int8_t{-128}, uint64_t{5}), -133);
    EXPECT_EQ(signed_subtract(std::numeric_limits<uint32_t>::max(), int64_t{-1}), int64_t{0x1'0000'0000});
    EXPECT_EQ(signed_subtract(uint64_t{1}, std::numeric_limits<int32_t>::min()), int64_t{0x8000'0001});
    EXPECT_EQ(signed_subtract(size_t{2}, ptrdiff_t{5}), -3);
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(cppext, signed_subtract_overflow_asserts)
{
    constexpr int64_t i64_min = std::numeric_limits<int64_t>::min();
    constexpr int64_t i64_max = std::numeric_limits<int64_t>::max();
    EXPECT_DEATH((void)signed_subtract(i64_min, int64_t{1}), "");
    EXPECT_DEATH((void)signed_subtract(i64_max, int64_t{-1}), "");
    EXPECT_DEATH((void)signed_subtract(int64_t{0}, i64_min), "");
    EXPECT_DEATH((void)signed_subtract(int64_t{-2}, i64_max), "");
    // uint64_t arguments above INT64_MAX are not representable.
    EXPECT_DEATH((void)signed_subtract(std::numeric_limits<uint64_t>::max(), uint64_t{0}), "");
    EXPECT_DEATH((void)signed_subtract(int8_t{0}, uint64_t{1} << 63), "");
}
#endif

TEST(cppext, try_fopen)
{
    const string path = testing::TempDir() + "meadow_cppext_try_fopen_test.txt";
    std::remove(path.c_str());

    // Write, then read back.
    {
        auto f = try_fopen(path.c_str(), "wb");
        ASSERT_TRUE(f.has_value()) << f.error();
        ASSERT_NE(*f, nullptr);
        EXPECT_GE(std::fputs("hello", *f), 0);
        EXPECT_EQ(std::fclose(*f), 0);
    }
    {
        auto f = try_fopen(path.c_str(), "rb");
        ASSERT_TRUE(f.has_value()) << f.error();
        char buf[16] = {};
        EXPECT_EQ(std::fread(buf, 1, sizeof(buf), *f), 5u);
        EXPECT_STREQ(buf, "hello");
        EXPECT_EQ(std::fclose(*f), 0);
    }
    EXPECT_EQ(std::remove(path.c_str()), 0);

    // Missing file, missing directory.
    {
        auto f = try_fopen(path.c_str(), "rb");
        ASSERT_FALSE(f.has_value());
        EXPECT_EQ(f.error(), ENOENT);
    }
    {
        const string bad_dir_path = testing::TempDir() + "meadow_no_such_dir/x.txt";
        auto f = try_fopen(bad_dir_path.c_str(), "wb");
        ASSERT_FALSE(f.has_value());
        EXPECT_EQ(f.error(), ENOENT);
    }
    // Opening a directory for writing fails (EISDIR on POSIX, EACCES on Windows).
    {
        auto f = try_fopen(testing::TempDir().c_str(), "wb");
        ASSERT_FALSE(f.has_value());
        EXPECT_NE(f.error(), 0);
    }
}

// CHECK and DCHECK, absl's or the fallbacks (without absl the message is ignored, but it must still compile).
TEST(cppext, CHECK_passes)
{
    int message_evaluations = 0;
    const auto message = [&] {
        ++message_evaluations;
        return std::string("message");
    };
    const int x = 1;
    CHECK(x == 1);
    CHECK(x == 1) << "with a message " << x;
    CHECK(x == 1) << message(); // Not evaluated on success.
    DCHECK(x == 1);
    DCHECK(x == 1) << message();
    EXPECT_EQ(message_evaluations, 0);

    // The macro's `else` doesn't steal the user's `else`.
    bool else_reached = false;
    if (x == 2)
        CHECK(false) << "not reached";
    else
        else_reached = true;
    EXPECT_TRUE(else_reached);
}

TEST(cppext, DCHECK_is_not_evaluated_with_NDEBUG)
{
    int evaluations = 0;
    // Not a constant true, otherwise clang would flag the failure branch as unreachable code.
    const auto count = [&] {
        return ++evaluations > 0;
    };
    DCHECK(count());
    DCHECK(count()) << "message";
#ifdef NDEBUG
    EXPECT_EQ(evaluations, 0);
#else
    EXPECT_EQ(evaluations, 2);
#endif
}

#if GTEST_HAS_DEATH_TEST
TEST(cppextDeathTest, CHECK_fails)
{
    const int value = 2;
    EXPECT_DEATH(CHECK(value == 1), "value == 1");
    EXPECT_DEATH(CHECK(value == 1) << "a message " << value, "value == 1");
  #ifdef NDEBUG
    DCHECK(value == 1) << "disabled";
  #else
    EXPECT_DEATH(DCHECK(value == 1), "value == 1");
    EXPECT_DEATH(DCHECK(value == 1) << "a message", "value == 1");
  #endif
}
#endif
