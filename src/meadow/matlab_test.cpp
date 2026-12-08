#include "meadow/file.h"
#include "meadow/math.h"
#include "meadow/matlab.h"

#include "meadow/span.h"

#include <gtest/gtest.h>

#include <complex>
#include <cstdint>
#include <limits>
#include <numbers>

TEST(matlab, mean)
{
    vector<double> vs({1.0, 2.0, 3.0});
    EXPECT_DOUBLE_EQ(matlab::mean(span<double>(vs.data(), 1)), 1.0);
    EXPECT_DOUBLE_EQ(matlab::mean(span<double>(vs.data(), 2)), 1.5);
    EXPECT_DOUBLE_EQ(matlab::mean(span<const double>(vs.data(), 3)), 2.0);
}

TEST(matlab, mean_int)
{
    vector<int> vs({1, 2, 3});
    EXPECT_DOUBLE_EQ(matlab::mean<double>(span<int>(vs.data(), 1)), 1.0);
    EXPECT_DOUBLE_EQ(matlab::mean<double>(span<int>(vs.data(), 2)), 1.5);
    EXPECT_DOUBLE_EQ(matlab::mean<double>(span<const int>(vs.data(), 3)), 2.0);
}

TEST(matlab, interp1)
{
    {
        vector<double> x = {7.0};
        vector<double> y = {8.0};
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 6.9), 8.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 7.0), 8.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 7.1), 8.0);
    }
    {
        vector<double> x = {7.0, 9.0};
        vector<double> y = {8.0, 12.0};
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 6.9), 8.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 7.0), 8.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 7.5), 9.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 8.0), 10.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 8.5), 11.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 9.0), 12.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 9.1), 12.0);
    }
    {
        vector<double> x = {7.0, 9.0, 10.0};
        vector<double> y = {8.0, 12.0, 20.0};
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 6.9), 8.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 7.0), 8.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 7.5), 9.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 8.0), 10.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 8.5), 11.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 9.0), 12.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 9.5), 16.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 10.0), 20.0);
        EXPECT_DOUBLE_EQ(matlab::interp1(x, y, 10.1), 20.0);
    }
}

TEST(matlab, deg2rad)
{
    EXPECT_DOUBLE_EQ(matlab::deg2rad(0.0), 0.0);
    EXPECT_DOUBLE_EQ(matlab::deg2rad(90.0), num::pi / 2);
    EXPECT_DOUBLE_EQ(matlab::deg2rad(-90.0), -num::pi / 2);
    EXPECT_DOUBLE_EQ(matlab::deg2rad(0), 0.0);
    EXPECT_DOUBLE_EQ(matlab::deg2rad(90), num::pi / 2);
    EXPECT_DOUBLE_EQ(matlab::deg2rad(-90), -num::pi / 2);
}

TEST(matlab, rad2deg)
{
    EXPECT_DOUBLE_EQ(matlab::rad2deg(0.0), 0.0);
    EXPECT_DOUBLE_EQ(matlab::rad2deg(num::pi / 2), 90);
    EXPECT_DOUBLE_EQ(matlab::rad2deg(-num::pi / 2), -90);
}

TEST(matlab, nextpow2_int8_t)
{
    const int8_t expected[] = {7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
                               7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
                               7, 7, 7, 7, 7, 7, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
                               6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 4, 4, 4, 4,
                               4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 1, 0, 0, 0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4,
                               5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
                               6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
                               7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
                               7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7};
    static_assert(sizeof(expected) == 256);
    // Note: the end of iota is exclusive, iterate over int to include 127.
    for (int x : vi::iota(-128, 128)) {
        EXPECT_EQ(matlab::nextpow2(iicast<int8_t>(x)), expected[x + 128]) << x;
    }
}

TEST(matlab, nextpow2_uint8_t)
{
    const uint8_t expected[] = {0, 0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
                                5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
                                6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
                                7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
                                7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
                                8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
                                8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
                                8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
                                8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
    static_assert(sizeof(expected) == 256);
    for (int x : vi::iota(0, 256)) {
        EXPECT_EQ(matlab::nextpow2(iicast<uint8_t>(x)), expected[x]) << x;
    }
}

TEST(matlab, nextpow2_int)
{
    EXPECT_EQ(matlab::nextpow2(12345), 14);
    EXPECT_EQ(matlab::nextpow2(65535), 16);
    EXPECT_EQ(matlab::nextpow2(65536), 16);
    EXPECT_EQ(matlab::nextpow2(65537), 17);
}

TEST(matlab, polyfit1)
{
    vector<double> xs = {1, -2, 5, 6, 9, 10};
    vector<double> ys = {-3, 5, 4, 8, 10, 11};
    auto r = matlab::polyfit1<double>(xs, ys);
    EXPECT_NEAR(r[0], 0.803432137285491, 1e-12);
    EXPECT_NEAR(r[1], 1.950078003120126, 1e-12);

    xs = {1.0, 2.0, 3.0};
    ys = {3.0, 5.0, 7.0};
    r = matlab::polyfit1<double>(xs, ys);
    EXPECT_DOUBLE_EQ(r[0], 2.0);
    EXPECT_DOUBLE_EQ(r[1], 1.0);
}

TEST(matlab, polyval)
{
    array<double, 4> cs{2, 3, 4, 5};
    constexpr double x = 7;
    ASSERT_EQ(matlab::polyval(span<const double>(cs.data(), 0), x), 0.0);
    ASSERT_EQ(matlab::polyval(span<const double>(cs.data(), 1), x), 2.0);
    ASSERT_EQ(matlab::polyval(span<const double>(cs.data(), 2), x), 17.0);
    ASSERT_EQ(matlab::polyval(span<const double>(cs.data(), 3), x), 123.0);
    ASSERT_EQ(matlab::polyval(span<const double>(cs.data(), 4), x), 866.0);
}

TEST(matlab, polyder)
{
    array<double, 4> cs{2, 3, 4, 5};
    ASSERT_EQ(matlab::polyder(span<const double>(cs.data(), 0)), std::vector<double>({0.0}));
    ASSERT_EQ(matlab::polyder(span<const double>(cs.data(), 1)), std::vector<double>({0.0}));
    ASSERT_EQ(matlab::polyder(span<const double>(cs.data(), 2)), std::vector<double>({2.0}));
    ASSERT_EQ(matlab::polyder(span<const double>(cs.data(), 3)), std::vector<double>({4.0, 3.0}));
    ASSERT_EQ(matlab::polyder(span<const double>(cs.data(), 4)), std::vector<double>({6.0, 6.0, 4.0}));
}

TEST(matlab, polyder_noalloc)
{
    array<double, 4> cs{2, 3, 4, 5};
    ASSERT_EQ(matlab::polyder_noalloc<12>(span<const double>(cs.data(), 0)), (std::inplace_vector<double, 12>({0.0})));
    ASSERT_EQ(matlab::polyder_noalloc<12>(span<const double>(cs.data(), 1)), (std::inplace_vector<double, 12>({0.0})));
    ASSERT_EQ(matlab::polyder_noalloc<12>(span<const double>(cs.data(), 2)), (std::inplace_vector<double, 12>({2.0})));
    ASSERT_EQ(
      matlab::polyder_noalloc<12>(span<const double>(cs.data(), 3)), (std::inplace_vector<double, 12>({4.0, 3.0}))
    );
    ASSERT_EQ(
      matlab::polyder_noalloc<12>(span<const double>(cs.data(), 4)), (std::inplace_vector<double, 12>({6.0, 6.0, 4.0}))
    );
}

TEST(matlab, roots2)
{
    {
        auto r = matlab::real_roots2<double>(array<double, 3>({3, 6, -105}));
        const auto e = std::inplace_vector<double, 2>({-7, 5});
        ASSERT_EQ(r, e);
    }
    {
        auto r = matlab::real_roots2<double>(array<double, 3>({3, -30, 75}));
        const auto e = std::inplace_vector<double, 2>({5});
        ASSERT_EQ(r, e);
    }
    {
        auto r = matlab::real_roots2<double>(array<double, 3>({3, 30, 75}));
        const auto e = std::inplace_vector<double, 2>({-5});
        ASSERT_EQ(r, e);
    }
    {
        auto r = matlab::real_roots2<double>(array<double, 3>({3, 5, 7}));
        ASSERT_TRUE(r.empty());
    }
    NOP;
}

#if MEADOW_HAS_EIGEN == 1
namespace
{
void expect_near(const vector<double>& x, const vector<double>& y, double e)
{
    ASSERT_EQ(x.size(), y.size());
    for (size_t i : vi::iota(0u, x.size())) {
        EXPECT_NEAR(x[i], y[i], e);
    }
}
} // namespace

TEST(matlab, polyfit)
{
    constexpr double eps = 1e-12;
    vector<double> xs = {-5, -3, 1, 2, 7, 11};
    vector<double> ys = {11, 13, 14, 7, 3, -2};
    {
        auto p = matlab::polyfit(mdspan_using_data_and_size(xs), mdspan_using_data_and_size(ys), 0);
        expect_near(p, vector<double>({7.666666666666668}), eps);
    }
    {
        auto p = matlab::polyfit(mdspan_using_data_and_size(xs), mdspan_using_data_and_size(ys), 1);
        expect_near(p, vector<double>({-0.921658986175115, 9.663594470046085}), eps);
    }
    {
        auto p = matlab::polyfit(mdspan_using_data_and_size(xs), mdspan_using_data_and_size(ys), 2);
        expect_near(p, vector<double>({-6.646772924152947e-02, -5.253642945037290e-01, 1.112024854000469e+01}), eps);
    }
    {
        auto p = matlab::polyfit(mdspan_using_data_and_size(xs), mdspan_using_data_and_size(ys), 3);
        expect_near(
          p,
          vector<double>(
            {1.071777767961007e-02, -1.590780807006455e-01, -8.295077324054219e-01, 1.227033362670373e+01}
          ),
          eps
        );
    }
    {
        auto p = matlab::polyfit(mdspan_using_data_and_size(xs), mdspan_using_data_and_size(ys), 4);
        expect_near(
          p,
          vector<double>(
            {-1.064021272966234e-03,
             2.394466621795351e-02,
             -1.485789244316916e-01,
             -1.148467745106906e+00,
             1.237102163786194e+01}
          ),
          eps
        );
    }
}

#endif

TEST(matlab, linspace)
{
    {
        const auto expected = vector<double>({2, 2.5, 3, 3.5, 4});
        ASSERT_EQ(matlab::linspace(2, 4, 5), expected);
    }
    {
        const auto expected = vector<double>({2, 0.5, -1, -2.5, -4});
        ASSERT_EQ(matlab::linspace(2, -4, 5), expected);
    }
}

static void assert_double_eq(const vector<double>& a, const vector<double>& b)
{
    ASSERT_EQ(a.size(), b.size());
    for (size_t i = 0; i < a.size(); ++i) {
        ASSERT_DOUBLE_EQ(a[i], b[i]);
    }
}

TEST(matlab, logspace)
{
    {
        assert_double_eq(matlab::logspace(-1, 2, 4), vector<double>({0.1, 1, 10, 100}));
    }
    {
        const auto expected = vector<double>({10, 1, 0.1});
        ASSERT_EQ(matlab::logspace(1, -1, 3), expected);
    }
}

static void test_datenum(int year, int month, int day, double expected)
{
    EXPECT_EQ(matlab::datenum(year, month, day), expected);
}

TEST(matlab, datenum)
{
    test_datenum(1900, 1, 1, 693962);
    test_datenum(1999, 12, 31, 730485);
    test_datenum(2021, 12, 23, 738513);
}

TEST(matlab, cov)
{
    const auto xs = vector<double>({1, 3, 1, 4, 1, 5});
    const auto ys = vector<double>({2, 5, 8, 5, 8, 4});
    {
        // Default is the sample variance, w = 0.
        const auto c = matlab::cov(xs, ys);
        EXPECT_EQ(c, matlab::cov(xs, ys, 0));
        EXPECT_DOUBLE_EQ(c[0][0], 3.1);
        EXPECT_DOUBLE_EQ(c[0][1], -1.3999999999999997);
        EXPECT_DOUBLE_EQ(c[1][0], c[0][1]);
        EXPECT_DOUBLE_EQ(c[1][1], 5.466666666666667);
    }
    {
        const auto c = matlab::cov(xs, ys, 1);
        EXPECT_DOUBLE_EQ(c[0][0], 2.5833333333333335);
        EXPECT_DOUBLE_EQ(c[0][1], -1.1666666666666663);
        EXPECT_DOUBLE_EQ(c[1][0], c[0][1]);
        EXPECT_DOUBLE_EQ(c[1][1], 4.555555555555555);
    }
    {
        // cov(xs, xs) is the variance of xs in every element.
        const auto c = matlab::cov(xs, xs);
        EXPECT_DOUBLE_EQ(c[0][0], 3.1);
        EXPECT_DOUBLE_EQ(c[0][1], 3.1);
        EXPECT_DOUBLE_EQ(c[1][0], 3.1);
        EXPECT_DOUBLE_EQ(c[1][1], 3.1);
    }
    {
        // A single sample has zero population variance.
        const auto c = matlab::cov(span<const double>(xs).first(1), span<const double>(ys).first(1), 1);
        EXPECT_EQ(
          c,
          (std::array<std::array<double, 2>, 2>{
            {{0, 0}, {0, 0}}
        })
        );
    }
}

TEST(matlab, cov2)
{
    const auto xs = {1.0, 3.0, 1.0, 4.0, 1.0, 5.0};
    const auto ys = {2.0, 5.0, 8.0, 5.0, 8.0, 4.0};
    const auto a = matlab::cov(xs, ys);
    const auto a0 = matlab::cov(xs, ys, 0);
    const auto a1 = matlab::cov(xs, ys, 1);
    constexpr double eps = 1e-15;
    EXPECT_EQ(a, a0);
    EXPECT_NEAR(a0[0][0], 3.1, eps);
    EXPECT_NEAR(a0[0][1], -1.4, eps);
    EXPECT_EQ(a0[1][0], a0[1][0]);
    EXPECT_NEAR(a0[1][1], 5.466666666666667, eps);
    EXPECT_NEAR(a1[0][0], 2.583333333333333, eps);
    EXPECT_NEAR(a1[0][1], -1.166666666666666, eps);
    EXPECT_EQ(a1[1][0], a1[1][0]);
    EXPECT_NEAR(a1[1][1], 4.555555555555556, eps);
}

TEST(matlab, var)
{
    const auto xs = vector<double>({1, 3, 1, 4, 1, 5});
    // Default is the sample variance, w = 0.
    EXPECT_DOUBLE_EQ(matlab::var(xs), matlab::var(xs, 0));
    EXPECT_DOUBLE_EQ(matlab::var(xs), 3.1);
    EXPECT_DOUBLE_EQ(matlab::var(xs, 1), 2.5833333333333335);
    // Same as the diagonal of cov.
    EXPECT_DOUBLE_EQ(matlab::var(xs), matlab::cov(xs, xs)[0][0]);
    // A single sample has zero population variance.
    EXPECT_DOUBLE_EQ(matlab::var(span<const double>(xs).first(1), 1), 0.0);
    // A constant input has zero variance.
    EXPECT_DOUBLE_EQ(matlab::var(vector<double>({7, 7, 7})), 0.0);
}

TEST(matlab, std)
{
    const auto xs = vector<double>({1, 3, 1, 4, 1, 5});
    EXPECT_DOUBLE_EQ(matlab::std(xs), matlab::std(xs, 0));
    EXPECT_DOUBLE_EQ(matlab::std(xs), 1.760681686165901);
    EXPECT_DOUBLE_EQ(matlab::std(xs, 1), 1.6072751268321592);
    EXPECT_DOUBLE_EQ(matlab::std(xs), sqrt(matlab::var(xs)));
}

TEST(matlab, MatrixReader)
{
    const MatrixReader<int> mr(2, 3, [](size_t r, size_t c) {
        return iicast<int>(10 * r + c);
    });
    EXPECT_EQ(mr.rows, 2u);
    EXPECT_EQ(mr.cols, 3u);
    EXPECT_EQ(mr.atFn(0, 0), 0);
    EXPECT_EQ(mr.atFn(1, 2), 12);
}

TEST(matlab, rad2deg_deg2rad_more)
{
    // Integers are converted to double, floats stay float.
    static_assert(std::is_same_v<decltype(matlab::rad2deg(1)), double>);
    static_assert(std::is_same_v<decltype(matlab::deg2rad(1)), double>);
    static_assert(std::is_same_v<decltype(matlab::rad2deg(1.0f)), float>);
    static_assert(std::is_same_v<decltype(matlab::deg2rad(1.0f)), float>);
    static_assert(matlab::rad2deg(0) == 0);
    EXPECT_DOUBLE_EQ(matlab::rad2deg(1), 57.295779513082323);
    EXPECT_DOUBLE_EQ(matlab::rad2deg(num::pi), 180.0);
    EXPECT_FLOAT_EQ(matlab::rad2deg(std::numbers::pi_v<float>), 180.0f);
    EXPECT_FLOAT_EQ(matlab::deg2rad(180.0f), std::numbers::pi_v<float>);
    EXPECT_DOUBLE_EQ(matlab::deg2rad(180), num::pi);
    for (double x : {-720.0, -33.3, 0.5, 45.0, 1000.0}) {
        EXPECT_DOUBLE_EQ(matlab::rad2deg(matlab::deg2rad(x)), x);
    }
}

namespace
{
fs::path save_ascii_test_path(string_view name)
{
    return fs::path(testing::TempDir()) / format("meadow_matlab_test_{}", name);
}

// The file is written in text mode, remove the '\r' of Windows line endings.
string read_text_file(const fs::path& path)
{
    auto s = read_file_to_string(path);
    EXPECT_TRUE(s.has_value());
    string r;
    for (char c : s.value_or("")) {
        if (c != '\r') {
            r.push_back(c);
        }
    }
    return r;
}
} // namespace

TEST(matlab, save_ascii_span)
{
    const auto path = save_ascii_test_path("span.txt");
    {
        const vector<int> xs = {1, -2, 30};
        ASSERT_TRUE(matlab::save_ascii(path, span<const int>(xs)).has_value());
        EXPECT_EQ(read_text_file(path), "1\n-2\n30\n");
    }
    {
        // Overwrites, the shortest round-trip representation is written.
        vector<double> xs = {0.1, -2.5, 1e100, 3};
        ASSERT_TRUE(matlab::save_ascii(path, span<double>(xs)).has_value());
        EXPECT_EQ(read_text_file(path), "0.1\n-2.5\n1e+100\n3\n");
    }
    {
        ASSERT_TRUE(matlab::save_ascii(path, span<const float>()).has_value());
        EXPECT_EQ(read_text_file(path), "");
    }
    fs::remove(path);
}

TEST(matlab, save_ascii_MatrixReader)
{
    const auto path = save_ascii_test_path("matrix.txt");
    const MatrixReader<double> mr(2, 3, [](size_t r, size_t c) {
        return ifcast<double>(10 * r + c) + 0.5;
    });
    ASSERT_TRUE(matlab::save_ascii(path, mr).has_value());
    EXPECT_EQ(read_text_file(path), "0.5 1.5 2.5 \n10.5 11.5 12.5 \n");

    // The path can also be a string.
    const MatrixReader<int> empty(0, 5, [](size_t, size_t) {
        return 0;
    });
    ASSERT_TRUE(matlab::save_ascii(path.string().c_str(), empty).has_value());
    EXPECT_EQ(read_text_file(path), "");
    fs::remove(path);
}

TEST(matlab, save_ascii_error)
{
    const auto path = save_ascii_test_path("nonexistent_dir") / "x.txt";
    const vector<int> xs = {1};
    const auto r = matlab::save_ascii(path, span<const int>(xs));
    ASSERT_FALSE(r.has_value());
    EXPECT_FALSE(r.error().empty());
    const auto r2 = matlab::save_ascii(path, MatrixReader<int>(1, 1, [](size_t, size_t) {
                                           return 0;
                                       }));
    ASSERT_FALSE(r2.has_value());
    EXPECT_EQ(r.error(), r2.error());
}

TEST(matlab, mean_more)
{
    // Any sized range: vector, array.
    EXPECT_DOUBLE_EQ(matlab::mean(vector<double>({-1, 4})), 1.5);
    EXPECT_FLOAT_EQ(matlab::mean(array<float, 3>{1, 2, 4}), 7.0f / 3);
    static_assert(std::is_same_v<decltype(matlab::mean(array<float, 3>{})), float>);
    // The elements are converted to R before summing, so integers don't overflow.
    const vector<int8_t> i8s = {100, 100, 100};
    EXPECT_DOUBLE_EQ(matlab::mean<double>(i8s), 100.0);
    const vector<int> big = {std::numeric_limits<int>::max(), std::numeric_limits<int>::max()};
    EXPECT_DOUBLE_EQ(matlab::mean<double>(big), std::numeric_limits<int>::max());
    // The result type can differ from the element type.
    static_assert(std::is_same_v<decltype(matlab::mean<float>(vector<double>{})), float>);
    EXPECT_FLOAT_EQ(matlab::mean<float>(vector<double>({1, 2})), 1.5f);
}

#if GTEST_HAS_DEATH_TEST
TEST(matlab, mean_empty_dies)
{
    EXPECT_DEATH((void)matlab::mean(vector<double>()), "");
}
#endif

TEST(matlab, interp1_more)
{
    // Non-uniform spacing, float.
    const vector<float> x = {0, 1, 4};
    const vector<float> v = {0, 10, -20};
    EXPECT_FLOAT_EQ(matlab::interp1(x, v, 0.25f), 2.5f);
    EXPECT_FLOAT_EQ(matlab::interp1(x, v, 2.5f), -5.0f);
    EXPECT_FLOAT_EQ(matlab::interp1(x, v, 4.0f), -20.0f);
    // The query can have a different type.
    EXPECT_FLOAT_EQ(matlab::interp1(x, v, 0.5), 5.0f);
    static_assert(std::is_same_v<decltype(matlab::interp1(x, v, 0.5)), float>);
    // Integer sample points.
    const vector<int> xi = {0, 2};
    const vector<double> vd = {1, 2};
    EXPECT_DOUBLE_EQ(matlab::interp1(xi, vd, 0.5), 1.25);
    // A NaN query returns NaN, like MATLAB.
    EXPECT_TRUE(std::isnan(matlab::interp1(x, v, NAN)));
    EXPECT_TRUE(std::isnan(matlab::interp1(xi, vd, NAN)));
}

TEST(matlab, nextpow2_more)
{
    static_assert(matlab::nextpow2(0) == 0);
    static_assert(matlab::nextpow2(1) == 0);
    static_assert(matlab::nextpow2(2) == 1);
    static_assert(matlab::nextpow2(3) == 2);
    static_assert(matlab::nextpow2(-3) == 2);
    static_assert(matlab::nextpow2(std::numeric_limits<int>::max()) == 31);
    static_assert(matlab::nextpow2(std::numeric_limits<int>::min()) == 31);
    static_assert(matlab::nextpow2(std::numeric_limits<int>::min() + 1) == 31);
    static_assert(matlab::nextpow2(std::numeric_limits<uint32_t>::max()) == 32);
    static_assert(matlab::nextpow2(uint32_t(1) << 31) == 31);
    static_assert(matlab::nextpow2((uint32_t(1) << 31) + 1) == 32);
    static_assert(matlab::nextpow2(std::numeric_limits<int64_t>::max()) == 63);
    static_assert(matlab::nextpow2(std::numeric_limits<int64_t>::min()) == 63);
    static_assert(matlab::nextpow2(int64_t(1) << 40) == 40);
    static_assert(matlab::nextpow2((int64_t(1) << 40) + 1) == 41);
    static_assert(matlab::nextpow2(std::numeric_limits<uint64_t>::max()) == 64);
    static_assert(matlab::nextpow2(uint64_t(1) << 63) == 63);
    static_assert(std::is_same_v<decltype(matlab::nextpow2(uint16_t(5))), uint16_t>);
    // Exhaustive for 16 bits: 2^nextpow2(|x|) >= |x| > 2^(nextpow2(|x|) - 1).
    for (int x : vi::iota(-32767, 32768)) {
        const auto p = matlab::nextpow2(iicast<int16_t>(x));
        const auto ax = std::abs(x);
        EXPECT_GE(int64_t(1) << p, ax) << x;
        if (ax > 1) {
            EXPECT_LT(int64_t(1) << (p - 1), ax) << x;
        }
    }
}

TEST(matlab, sum)
{
    EXPECT_EQ(matlab::sum({}), 0.0);
    EXPECT_EQ(matlab::sum({2.5}), 2.5);
    EXPECT_EQ(matlab::sum({1, -2, 3.5}), 2.5);
    EXPECT_TRUE(std::isnan(matlab::sum({1, NAN})));
}

TEST(matlab, divide_assign)
{
    using matlab::operator/=;
    vector<double> xs = {1, -2, 3};
    xs /= 2;
    EXPECT_EQ(xs, vector<double>({0.5, -1, 1.5}));
    vector<double> empty;
    empty /= 2;
    EXPECT_TRUE(empty.empty());
    xs /= 0;
    EXPECT_EQ(xs, vector<double>({INFINITY, -INFINITY, INFINITY}));
}

TEST(matlab, polyfit1_more)
{
    // float
    const vector<float> xs = {1, 2, 3, 4};
    const vector<float> ys = {-1, 1, 3, 5};
    const auto r = matlab::polyfit1<float>(xs, ys);
    EXPECT_FLOAT_EQ(r[0], 2);
    EXPECT_FLOAT_EQ(r[1], -3);
    // Two points: the line through them.
    const auto r2 = matlab::polyfit1<double>(vector<double>({-1, 3}), vector<double>({5, -3}));
    EXPECT_DOUBLE_EQ(r2[0], -2);
    EXPECT_DOUBLE_EQ(r2[1], 3);
    // Constant ys: zero slope.
    const auto r3 = matlab::polyfit1<double>(vector<double>({1, 5, 7}), vector<double>({4, 4, 4}));
    EXPECT_DOUBLE_EQ(r3[0], 0);
    EXPECT_DOUBLE_EQ(r3[1], 4);
}

TEST(matlab, polyval_more)
{
    const vector<float> fs = {1, 0, -2}; // x^2 - 2
    EXPECT_FLOAT_EQ(matlab::polyval(span<const float>(fs), 3.0f), 7.0f);
    static_assert(std::is_same_v<decltype(matlab::polyval(span<const float>(fs), 3.0f)), float>);
    EXPECT_EQ(matlab::polyval(span<const double>(vector<double>({2, 3, 4, 5})), -1.0), 2.0);

    using C = std::complex<double>;
    const vector<double> ds = {1, 0, 1}; // x^2 + 1
    EXPECT_EQ(matlab::polyval(span<const double>(ds), C(0, 1)), C(0, 0));
    EXPECT_EQ(matlab::polyval(span<const double>(ds), C(1, 1)), C(1, 2));
    const vector<C> cs = {C(0, 1), C(2, 0)}; // i*x + 2
    EXPECT_EQ(matlab::polyval(span<const C>(cs), C(0, 1)), C(1, 0));
    EXPECT_EQ(matlab::polyval(span<const C>(cs.data(), 0), C(0, 1)), C(0, 0));
}

TEST(matlab, polyder_more)
{
    const vector<float> fs = {3, 2, 1, 0}; // 3x^3 + 2x^2 + x
    EXPECT_EQ(matlab::polyder(span<const float>(fs)), vector<float>({9, 4, 1}));
    EXPECT_EQ(matlab::polyder_noalloc<3>(span<const float>(fs)), (std::inplace_vector<float, 3>({9, 4, 1})));
    // Leading zeros are kept (MATLAB removes them).
    const vector<double> ds = {0, 0, 5, 1};
    EXPECT_EQ(matlab::polyder(span<const double>(ds)), vector<double>({0, 0, 5}));
    // The result fits exactly in the inplace_vector.
    EXPECT_EQ(matlab::polyder_noalloc<1>(span<const double>(ds).first(1)), (std::inplace_vector<double, 1>({0})));
    EXPECT_EQ(matlab::polyder_noalloc<1>(span<const double>(ds).last(2)), (std::inplace_vector<double, 1>({5})));
}

TEST(matlab, real_roots2_more)
{
    // Negative leading coefficient: the roots are still sorted.
    EXPECT_EQ(matlab::real_roots2<double>(array<double, 3>({-1, 0, 4})), (std::inplace_vector<double, 2>({-2, 2})));
    // float
    EXPECT_EQ(matlab::real_roots2<float>(array<float, 3>({2, -2, -4})), (std::inplace_vector<float, 2>({-1, 2})));
    EXPECT_EQ(matlab::real_roots2<float>(array<float, 3>({1, 2, 1})), (std::inplace_vector<float, 2>({-1})));
    EXPECT_TRUE(matlab::real_roots2<float>(array<float, 3>({1, 0, 1})).empty());
    // A zero root.
    EXPECT_EQ(matlab::real_roots2<double>(array<double, 3>({1, -3, 0})), (std::inplace_vector<double, 2>({0, 3})));
    EXPECT_EQ(matlab::real_roots2<double>(array<double, 3>({1, 3, 0})), (std::inplace_vector<double, 2>({-3, 0})));
    EXPECT_EQ(matlab::real_roots2<double>(array<double, 3>({2, 0, 0})), (std::inplace_vector<double, 2>({0})));
    // b == 0
    EXPECT_EQ(matlab::real_roots2<double>(array<double, 3>({1, 0, -4})), (std::inplace_vector<double, 2>({-2, 2})));

    // Zero leading coefficient: linear equation.
    EXPECT_EQ(matlab::real_roots2<double>(array<double, 3>({0, 2, -3})), (std::inplace_vector<double, 2>({1.5})));
    EXPECT_EQ(matlab::real_roots2<float>(array<float, 3>({0, -4, 1})), (std::inplace_vector<float, 2>({0.25f})));
    EXPECT_EQ(matlab::real_roots2<double>(array<double, 3>({0, 5, 0})), (std::inplace_vector<double, 2>({0})));
    // Constant: no root (or every x, for 0).
    EXPECT_TRUE(matlab::real_roots2<double>(array<double, 3>({0, 0, 1})).empty());
    EXPECT_TRUE(matlab::real_roots2<double>(array<double, 3>({0, 0, 0})).empty());

    // No cancellation: x^2 + 1e9 x + 1 has the roots ~-1e9 and ~-1e-9. The textbook formula gives 0 for the small one.
    const auto r = matlab::real_roots2<double>(array<double, 3>({1, 1e9, 1}));
    ASSERT_EQ(r.size(), 2u);
    EXPECT_DOUBLE_EQ(r[0], -1e9);
    EXPECT_DOUBLE_EQ(r[1], -1e-9);
    const auto rf = matlab::real_roots2<float>(array<float, 3>({1, -1e4f, 1}));
    ASSERT_EQ(rf.size(), 2u);
    EXPECT_FLOAT_EQ(rf[0], 1e-4f);
    EXPECT_FLOAT_EQ(rf[1], 1e4f);
    // Tiny leading coefficient: close to the linear root.
    const auto rt = matlab::real_roots2<double>(array<double, 3>({1e-20, 2, -3}));
    ASSERT_EQ(rt.size(), 2u);
    EXPECT_DOUBLE_EQ(rt[1], 1.5);
}

#if MEADOW_HAS_EIGEN == 1
TEST(matlab, polyfit_more)
{
    // Exact fit of y = 2x^2 - 3x + 1.
    const vector<double> xs = {-2, -1, 0, 1, 2, 3};
    vector<double> ys;
    for (auto x : xs) {
        ys.push_back(2 * x * x - 3 * x + 1);
    }
    expect_near(matlab::polyfit(mdspan_using_data_and_size(xs), mdspan_using_data_and_size(ys), 2), {2, -3, 1}, 1e-12);
    // Interpolation: n == degree + 1.
    expect_near(
      matlab::polyfit(
        mdspan_using_data_and_size(span<const double>(xs).first(3)),
        mdspan_using_data_and_size(span<const double>(ys).first(3)),
        2
      ),
      {2, -3, 1},
      1e-12
    );
    // Strided input: every other element of interleaved {x, y} pairs.
    vector<double> xys;
    for (size_t i = 0; i < xs.size(); ++i) {
        xys.push_back(xs[i]);
        xys.push_back(ys[i]);
    }
    expect_near(
      matlab::polyfit(
        mdspan_from_data_size_stride(xys.data(), xs.size(), 2),
        mdspan_from_data_size_stride(xys.data() + 1, xs.size(), 2),
        2
      ),
      {2, -3, 1},
      1e-12
    );
}
#endif

TEST(matlab, linspace_more)
{
    EXPECT_TRUE(matlab::linspace(1, 2, 0).empty());
    // Like MATLAB, n = 1 returns the end point.
    EXPECT_EQ(matlab::linspace(1, 2, 1), vector<double>({2}));
    EXPECT_EQ(matlab::linspace(1, 2, 2), vector<double>({1, 2}));
    EXPECT_EQ(matlab::linspace(3, 3, 3), vector<double>({3, 3, 3}));
    // The end points are exact and the values are monotonic.
    for (size_t n : {3u, 7u, 49u, 50u, 98u, 100u, 1000u}) {
        for (auto [x1, x2] : {pair(0.0, 1.0), pair(-1.0, 0.1), pair(0.3, -7.0), pair(1e-3, 1e3)}) {
            const auto r = matlab::linspace(x1, x2, n);
            ASSERT_EQ(r.size(), n);
            EXPECT_EQ(r.front(), x1);
            EXPECT_EQ(r.back(), x2) << n;
            for (size_t i = 1; i < n; ++i) {
                if (x1 < x2) {
                    EXPECT_LT(r[i - 1], r[i]);
                } else {
                    EXPECT_GT(r[i - 1], r[i]);
                }
            }
        }
    }
}

TEST(matlab, logspace_more)
{
    EXPECT_TRUE(matlab::logspace(1, 2, 0).empty());
    EXPECT_EQ(matlab::logspace(1, 2, 1), vector<double>({100}));
    EXPECT_EQ(matlab::logspace(0, 3, 4), vector<double>({1, 10, 100, 1000}));
    const auto r = matlab::logspace(-2, 1, 50);
    EXPECT_EQ(r.front(), 0.01);
    EXPECT_EQ(r.back(), 10);
}

TEST(matlab, datenum_more)
{
    using namespace std::chrono;
    // MATLAB: datenum(0, 1, 1) == 1, datenum(1, 1, 1) == 367 (year 0 is a leap year).
    test_datenum(0, 1, 1, 1);
    test_datenum(1, 1, 1, 367);
    test_datenum(1970, 1, 1, 719529);
    test_datenum(2000, 1, 1, 730486);
    test_datenum(2000, 2, 29, 730545);
    test_datenum(2000, 3, 1, 730546);
    test_datenum(1900, 3, 1, 694021); // 1900 is not a leap year.
    // The overloads agree.
    const year_month_day ymd{year(2021), month(12), day(23)};
    EXPECT_EQ(matlab::datenum(ymd), 738513);
    EXPECT_EQ(matlab::datenum(local_days(ymd)), 738513);
    EXPECT_EQ(matlab::datenum(local_days(ymd) + days(1)), 738514);
    // year_month_day::operator local_days normalizes the last day.
    EXPECT_EQ(matlab::datenum(local_days(2024y / February / last)), matlab::datenum(2024, 2, 29));
}

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(matlab, datenum_invalid_date_asserts)
{
    EXPECT_DEATH((void)matlab::datenum(2021, 2, 29), "");
    EXPECT_DEATH((void)matlab::datenum(2021, 13, 1), "");
    EXPECT_DEATH((void)matlab::datenum(2021, -1, 1), "");
}
#endif

TEST(matlab, cov_var_std_more)
{
    // Invariant to a constant offset (the deviations are computed from the means, not from raw sums).
    const auto xs = vector<double>({1, 3, 1, 4, 1, 5});
    const auto ys = vector<double>({2, 5, 8, 5, 8, 4});
    vector<double> xs_off, ys_off;
    for (size_t i = 0; i < xs.size(); ++i) {
        xs_off.push_back(xs[i] + 1e9);
        ys_off.push_back(ys[i] - 1e9);
    }
    const auto c = matlab::cov(xs, ys);
    const auto c_off = matlab::cov(xs_off, ys_off);
    for (size_t i = 0; i < 2; ++i) {
        for (size_t j = 0; j < 2; ++j) {
            EXPECT_NEAR(c_off[i][j], c[i][j], 1e-6);
        }
    }
    EXPECT_NEAR(matlab::var(xs_off), 3.1, 1e-6);
    // Two samples.
    EXPECT_DOUBLE_EQ(matlab::var(vector<double>({1, 3})), 2.0);
    EXPECT_DOUBLE_EQ(matlab::var(vector<double>({1, 3}), 1), 1.0);
    EXPECT_DOUBLE_EQ(matlab::std(vector<double>({1, 3}), 1), 1.0);
    // A single sample with w = 0 divides 0 by 0 (precondition violated).
    EXPECT_TRUE(std::isnan(matlab::var(vector<double>({5}))));
}

#if GTEST_HAS_DEATH_TEST
TEST(matlab, cov_var_std_invalid_arguments_die)
{
    const auto xs = vector<double>({1, 2, 3});
    EXPECT_DEATH((void)matlab::cov(xs, xs, 2), "");
    EXPECT_DEATH((void)matlab::cov(xs, xs, -1), "");
    EXPECT_DEATH((void)matlab::cov(xs, vector<double>({1, 2})), "");
    EXPECT_DEATH((void)matlab::var(xs, 2), "");
    EXPECT_DEATH((void)matlab::std(xs, 2), "");
    EXPECT_DEATH((void)matlab::var(vector<double>()), "");
}
#endif
