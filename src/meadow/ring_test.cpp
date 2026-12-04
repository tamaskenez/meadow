#include "meadow/ring.h"

#include <gtest/gtest.h>

#include <string>

TEST(ring, emplace_back_fills_then_wraps)
{
    SaturatingRingVector<int, 3> r;
    const int* first = &r.emplace_back(10);
    ASSERT_EQ(*first, 10);
    ASSERT_EQ(r.emplace_back(11), 11);
    const int* third = &r.emplace_back(12);
    ASSERT_EQ(*third, 12);
    // Full: wraps over, replacing the oldest item in place.
    int& fourth = r.emplace_back(13);
    ASSERT_EQ(&fourth, first);
    ASSERT_EQ(fourth, 13);
    ASSERT_EQ(r.emplace_back(14), 14);
    ASSERT_EQ(&r.emplace_back(15), third);
}

TEST(ring, push_back_then_emplace_back)
{
    SaturatingRingVector<std::string, 2> r;
    r.push_back(std::string("a"));
    const std::string b = "b";
    r.push_back(b);
    // Full after 2 pushes, the next item replaces "a".
    ASSERT_EQ(r.emplace_back("c"), "c");
}

TEST(ring, emplace_back_multiple_arguments)
{
    SaturatingRingVector<std::string, 2> r;
    ASSERT_EQ(r.emplace_back(3u, 'x'), "xxx");
    ASSERT_EQ(r.emplace_back("abcdef", 2u), "ab");
    ASSERT_EQ(r.emplace_back(1u, 'y'), "y");
}
