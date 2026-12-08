#include "meadow/matlab_statistics.h"

#include "meadow/span.h"

#include <gtest/gtest.h>

TEST(matlab_statistics, corr)
{
    const auto xs = vector<double>({1, 2, 3, 4, 5});
    {
        const auto ys = vector<double>({2, 1, 4, 3, 7});
        EXPECT_DOUBLE_EQ(matlab::corr(xs, ys), 0.8241633836921342);
    }
    {
        // Perfect positive and negative correlation.
        const auto ys = vector<double>({3, 5, 7, 9, 11});
        EXPECT_DOUBLE_EQ(matlab::corr(xs, ys), 1.0);
        const auto zs = vector<double>({11, 9, 7, 5, 3});
        EXPECT_DOUBLE_EQ(matlab::corr(xs, zs), -1.0);
    }
    {
        // A constant input has zero variance.
        const auto ys = vector<double>({2, 2, 2, 2, 2});
        EXPECT_TRUE(std::isnan(matlab::corr(xs, ys)));
    }
    {
        const auto ys = vector<double>({7.0});
        EXPECT_TRUE(std::isnan(matlab::corr(span<const double>(xs).first(1), ys)));
    }
}

TEST(matlab_statistics, corr2)
{
    const auto xs = {1.0, 3.0, 1.0, 4.0, 1.0, 5.0};
    const auto ys = {2.0, 5.0, 8.0, 5.0, 8.0, 4.0};
    const auto a = matlab::corr(xs, ys);
    EXPECT_NEAR(a, -0.340083758831913, 1e-15);
}

TEST(matlab_statistics, corr_more)
{
    const auto xs = vector<double>({1, 3, 1, 4, 1, 5});
    const auto ys = vector<double>({2, 5, 8, 5, 8, 4});
    const double r = matlab::corr(xs, ys);
    // Symmetric.
    EXPECT_DOUBLE_EQ(matlab::corr(ys, xs), r);
    // Self-correlation.
    EXPECT_DOUBLE_EQ(matlab::corr(xs, xs), 1.0);
    // Invariant to offset and positive scale, a negative scale flips the sign.
    vector<double> ys2, ys3;
    for (auto y : ys) {
        ys2.push_back(3 * y + 1e9);
        ys3.push_back(-0.5 * y + 7);
    }
    EXPECT_NEAR(matlab::corr(xs, ys2), r, 1e-9);
    EXPECT_NEAR(matlab::corr(xs, ys3), -r, 1e-15);
    // Uncorrelated.
    EXPECT_NEAR(matlab::corr(vector<double>({1, 2, 3, 4}), vector<double>({1, -1, -1, 1})), 0.0, 1e-15);
    // Within [-1, 1].
    EXPECT_LE(std::abs(r), 1.0);
}

#if GTEST_HAS_DEATH_TEST
TEST(matlab_statistics, corr_invalid_arguments_die)
{
    EXPECT_DEATH((void)matlab::corr(vector<double>({1, 2, 3}), vector<double>({1, 2})), "");
    EXPECT_DEATH((void)matlab::corr(vector<double>(), vector<double>()), "");
}
#endif
