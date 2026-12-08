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

TEST(iosr_statistics_quantile, hyndman_fan_method)
{
    using iosr::statistics::detail::hyndman_fan_method;
    constexpr double N = 5;

    const auto r4 = hyndman_fan_method(HyndmanFanMethodType::R4);
    EXPECT_TRUE(r4.min_con(N, 0.19));
    EXPECT_FALSE(r4.min_con(N, 0.2));
    EXPECT_FALSE(r4.max_con(N, 0.99));
    EXPECT_TRUE(r4.max_con(N, 1));
    EXPECT_DOUBLE_EQ(r4.h(N, 0.5), 2.5); // N p

    const auto r7 = hyndman_fan_method(HyndmanFanMethodType::R7);
    EXPECT_FALSE(r7.min_con(N, 0));
    EXPECT_FALSE(r7.max_con(N, 0.99));
    EXPECT_TRUE(r7.max_con(N, 1));
    EXPECT_DOUBLE_EQ(r7.h(N, 0), 1);   // (N - 1) p + 1
    EXPECT_DOUBLE_EQ(r7.h(N, 0.5), 3); // The median.
    EXPECT_DOUBLE_EQ(r7.h(N, 1), N);

    const auto r8 = hyndman_fan_method(HyndmanFanMethodType::R8);
    // min_con: p < (2/3) / (N + 1/3) = 0.125, max_con: p >= (N - 1/3) / (N + 1/3) = 0.875
    EXPECT_TRUE(r8.min_con(N, 0.124));
    EXPECT_FALSE(r8.min_con(N, 0.126));
    EXPECT_FALSE(r8.max_con(N, 0.874));
    EXPECT_TRUE(r8.max_con(N, 0.876));
    EXPECT_DOUBLE_EQ(r8.h(N, 0.5), 3); // (N + 1/3) p + 1/3
    // h is 1 and N at the boundaries of min_con and max_con.
    EXPECT_DOUBLE_EQ(r8.h(N, (2.0 / 3) / (N + 1.0 / 3)), 1);
    EXPECT_DOUBLE_EQ(r8.h(N, (N - 1.0 / 3) / (N + 1.0 / 3)), N);
}

TEST(iosr_statistics_quantile, median_and_order)
{
    // Even N: R7 and R8 return the mean of the two middle values as the median, R4 (h = N p = 2) the lower one.
    const vector<float> x = {4, 1, 3, 2};
    expect_near(quantile(x, vector<float>{0.5f}, HyndmanFanMethodType::R4), {2});
    expect_near(quantile(x, vector<float>{0.5f}, HyndmanFanMethodType::R7), {2.5f});
    expect_near(quantile(x, vector<float>{0.5f}, HyndmanFanMethodType::R8), {2.5f});
    // R7 matches MATLAB's prctile / numpy's default linear method: quantile([1 2 3 4], 0.25) == 1.75.
    expect_near(quantile(x, vector<float>{0.25f}, HyndmanFanMethodType::R7), {1.75f});
    // The default method is R8. The order of p is kept, p can repeat, p can be empty.
    const vector<float> p = {1, 0, 0.5f, 0.5f};
    EXPECT_EQ(quantile(x, p), quantile(x, p, HyndmanFanMethodType::R8));
    expect_near(quantile(x, p), {4, 1, 2.5f, 2.5f});
    EXPECT_TRUE(quantile(x, vector<float>{}).empty());
    // Monotonic in p.
    for (auto method : {HyndmanFanMethodType::R4, HyndmanFanMethodType::R7, HyndmanFanMethodType::R8}) {
        float prev = -INFINITY;
        for (int i = 0; i <= 100; ++i) {
            const float q = quantile(x, vector<float>{float(i) / 100}, method)[0];
            EXPECT_GE(q, prev);
            prev = q;
        }
    }
}

TEST(iosr_statistics_quantile, weighted_more)
{
    const vector<float> x = {1, 2, 3};
    const vector<float> w = {1, 1, 2};
    // Cumulative weights normalized to N = 3: 0.75 1.5 3. With R7 h = 2p + 1.
    // h = 1.5 is exactly a cumulative weight: the result is that element (not interpolated, unlike the reference).
    expect_near(quantile(x, vector<float>{0.25f}, HyndmanFanMethodType::R7, w), {2});
    // p = 1 returns the maximum. p = 0 returns the minimum only for methods with a min_con: R7 has none, its
    // h = 1 is mapped to the weighted index 1 + (1 - 0.75) / (1.5 - 0.75), as in the reference.
    expect_near(quantile(x, vector<float>{0, 1}, HyndmanFanMethodType::R7, w), {1 + 1.0f / 3, 3});
    expect_near(quantile(x, vector<float>{0, 1}, HyndmanFanMethodType::R8, w), {1, 3});
    // Scaling the weights doesn't matter.
    const vector<float> w10 = {10, 10, 20};
    const vector<float> p = {0.1f, 0.3f, 0.5f, 0.7f, 0.9f};
    for (auto method : {HyndmanFanMethodType::R4, HyndmanFanMethodType::R7, HyndmanFanMethodType::R8}) {
        expect_near(quantile(x, p, method, w10), quantile(x, p, method, w));
    }
    // The weights follow their samples when sorting, and the weight of a NaN sample is dropped.
    const vector<float> x_shuffled = {3, NAN, 1, 2};
    const vector<float> w_shuffled = {2, 100, 1, 1};
    for (auto method : {HyndmanFanMethodType::R4, HyndmanFanMethodType::R7, HyndmanFanMethodType::R8}) {
        expect_near(quantile(x_shuffled, p, method, w_shuffled), quantile(x, p, method, w));
    }
}

#if GTEST_HAS_DEATH_TEST
TEST(iosr_statistics_quantile, invalid_arguments_die)
{
    const vector<float> x = {1, 2, 3};
    EXPECT_DEATH((void)quantile(x, vector<float>{-0.1f}), "");
    EXPECT_DEATH((void)quantile(x, vector<float>{1.1f}), "");
    EXPECT_DEATH((void)quantile(x, vector<float>{NAN}), "");
    EXPECT_DEATH((void)quantile(x, vector<float>{0.5f}, HyndmanFanMethodType::R8, vector<float>{1, 1}), "");
}
#endif
