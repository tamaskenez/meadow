#include "meadow/ranges.h"

#include <gtest/gtest.h>

#include <array>
#include <span>
#include <vector>

TEST(ranges, divide_equals)
{
    std::vector<int> xs0 = {27, 12, 30};
    const std::vector<int> ys = {3, 4, 5};

    {
        auto xs = xs0;
        range_divide_equals(xs, ys);
        for (unsigned i = 0; i < xs.size(); ++i) {
            EXPECT_EQ(xs[i], xs0[i] / ys[i]);
        }
    }

    {
        auto xs = xs0;
        range_divide_equals(std::span(xs), std::span(ys));
        for (unsigned i = 0; i < xs.size(); ++i) {
            EXPECT_EQ(xs[i], xs0[i] / ys[i]);
        }
    }

    {
        auto xs = xs0;
        range_divide_equals(xs, 3);
        for (unsigned i = 0; i < xs.size(); ++i) {
            EXPECT_EQ(xs[i], xs0[i] / 3);
        }
    }

    {
        auto xs = xs0;
        range_divide_equals(std::span(xs), 3);
        for (unsigned i = 0; i < xs.size(); ++i) {
            EXPECT_EQ(xs[i], xs0[i] / 3);
        }
    }
}

TEST(ranges, plus_equals)
{
    std::vector<int> xs = {1, 2, 3};
    range_plus_equals(xs, std::vector<int>{10, 20, 30});
    EXPECT_EQ(xs, (std::vector<int>{11, 22, 33}));
    range_plus_equals(std::span(xs), 1);
    EXPECT_EQ(xs, (std::vector<int>{12, 23, 34}));
}

TEST(ranges, minus_equals)
{
    std::vector<int> xs = {10, 20, 30};
    const std::array<int, 3> ys = {1, 2, 3};
    range_minus_equals(xs, ys);
    EXPECT_EQ(xs, (std::vector<int>{9, 18, 27}));
    range_minus_equals(xs, 9);
    EXPECT_EQ(xs, (std::vector<int>{0, 9, 18}));
}

TEST(ranges, multiply_equals)
{
    std::array<double, 3> xs = {1.0, 2.0, 3.0};
    range_multiply_equals(xs, std::span<const double>(std::array<double, 3>{2.0, 0.5, -1.0}));
    EXPECT_EQ(xs, (std::array<double, 3>{2.0, 1.0, -3.0}));
    range_multiply_equals(xs, 2);
    EXPECT_EQ(xs, (std::array<double, 3>{4.0, 2.0, -6.0}));
}

TEST(ranges, mixed_element_types_and_empty)
{
    std::vector<double> xs = {1.0, 2.0};
    range_plus_equals(xs, std::vector<int>{1, 2});
    EXPECT_EQ(xs, (std::vector<double>{2.0, 4.0}));
    range_divide_equals(xs, 4);
    EXPECT_EQ(xs, (std::vector<double>{0.5, 1.0}));

    std::vector<int> empty;
    range_plus_equals(empty, std::vector<int>{});
    range_multiply_equals(empty, 3);
    EXPECT_TRUE(empty.empty());
}
