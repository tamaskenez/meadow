#include "meadow/iosr_statistics_quantile.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

using iosr::statistics::HyndmanFanMethodType;
using iosr::statistics::quantile;

namespace
{
void expect_near(const vector<float>& actual, const vector<float>& expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (size_t i = 0; i < actual.size(); ++i) {
        EXPECT_NEAR(actual[i], expected[i], 1e-5) << "i = " << i;
    }
}
} // namespace

TEST(iosr_statistics_quantile, unweighted)
{
    const vector<float> x = {3, 1, 4, 1, 5}; // Sorted: 1 1 3 4 5
    const vector<float> p = {0, 0.1f, 0.25f, 0.3f, 0.5f, 0.75f, 0.9f, 1};
    expect_near(quantile(x, p, HyndmanFanMethodType::R4), {1, 1, 1, 1, 2, 3.75f, 4.5f, 5});
    expect_near(quantile(x, p, HyndmanFanMethodType::R7), {1, 1, 1, 1.4f, 3, 4, 4.6f, 5});
    expect_near(quantile(x, p, HyndmanFanMethodType::R8), {1, 1, 1, 1, 3, 4.3333333f, 5, 5});
}

TEST(iosr_statistics_quantile, uniform_weights_equal_unweighted)
{
    const vector<float> x = {3, 1, 4, 1, 5, 9, 2, 6};
    const vector<float> w(x.size(), 0.5f);
    const vector<float> p = {0, 0.1f, 0.25f, 0.3f, 0.5f, 0.75f, 0.9f, 1};
    for (auto method : {HyndmanFanMethodType::R4, HyndmanFanMethodType::R7, HyndmanFanMethodType::R8}) {
        expect_near(quantile(x, p, method, w), quantile(x, p, method));
    }
}

TEST(iosr_statistics_quantile, weighted)
{
    // Cumulative weights normalized to N = 3: 0.75 1.5 3; h = 2 -> weighted index 2 + (2 - 1.5) / (3 - 1.5).
    const vector<float> x = {1, 2, 3};
    const vector<float> w = {1, 1, 2};
    const vector<float> p = {0.5f};
    expect_near(quantile(x, p, HyndmanFanMethodType::R7, w), {2 + 1.0f / 3});
}

TEST(iosr_statistics_quantile, special_cases)
{
    const vector<float> p = {0, 0.5f, 1};
    const auto nan = std::numeric_limits<float>::quiet_NaN();

    // NaNs are ignored.
    expect_near(quantile(vector<float>{nan, 2, 1}, p, HyndmanFanMethodType::R7), {1, 1.5f, 2});

    expect_near(quantile(vector<float>{7}, p), {7, 7, 7});

    for (auto q : quantile(vector<float>{}, p)) {
        EXPECT_TRUE(std::isnan(q));
    }
    for (auto q : quantile(vector<float>{nan}, p)) {
        EXPECT_TRUE(std::isnan(q));
    }
}
