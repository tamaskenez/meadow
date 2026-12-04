#include "meadow/span.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string>
#include <type_traits>
#include <vector>

namespace span_test
{
// A container whose size() is signed, like Eigen's or Qt's: the helpers cast it to std::size_t.
struct SignedSizeBuffer {
    std::array<int, 4> storage{1, 2, 3, 4};
    int* data()
    {
        return storage.data();
    }
    int size() const
    {
        return 4;
    }
};
} // namespace span_test

TEST(span, span_from_data_size_vector)
{
    std::vector<int> v{1, 2, 3};
    auto s = span_from_data_size(v);
    static_assert(std::is_same_v<decltype(s), std::span<int>>);
    EXPECT_EQ(s.data(), v.data());
    EXPECT_EQ(s.size(), 3u);
    s[1] = 20;
    EXPECT_EQ(v[1], 20);
}

TEST(span, span_from_data_size_const_and_empty)
{
    const std::vector<double> cv{1.5, 2.5};
    auto s = span_from_data_size(cv);
    static_assert(std::is_same_v<decltype(s), std::span<const double>>);
    EXPECT_EQ(s.data(), cv.data());
    EXPECT_EQ(s.size(), 2u);

    std::vector<int> empty;
    EXPECT_TRUE(span_from_data_size(empty).empty());
}

TEST(span, span_from_data_size_array_string_and_signed_size)
{
    std::array<int, 3> a{4, 5, 6};
    auto sa = span_from_data_size(a);
    // Always a dynamic extent, even for std::array.
    static_assert(decltype(sa)::extent == std::dynamic_extent);
    EXPECT_EQ(sa.data(), a.data());
    EXPECT_EQ(sa.size(), 3u);

    std::string str = "abc";
    auto ss = span_from_data_size(str);
    static_assert(std::is_same_v<decltype(ss), std::span<char>>);
    EXPECT_EQ(ss.size(), 3u);
    EXPECT_EQ(ss[2], 'c');

    span_test::SignedSizeBuffer b;
    auto sb = span_from_data_size(b);
    EXPECT_EQ(sb.data(), b.storage.data());
    EXPECT_EQ(sb.size(), 4u);
}

TEST(span, mdspan_using_data_and_size)
{
    std::vector<int> v{1, 2, 3, 4};
    auto m = mdspan_using_data_and_size(v);
    static_assert(decltype(m)::rank() == 1);
    static_assert(std::is_same_v<decltype(m)::element_type, int>);
    static_assert(std::is_same_v<decltype(m)::layout_type, std::layout_right>);
    EXPECT_EQ(m.data_handle(), v.data());
    EXPECT_EQ(m.extent(0), 4u);
    EXPECT_EQ(m.size(), 4u);
    EXPECT_EQ(m[3], 4);
    m[0] = 10;
    EXPECT_EQ(v[0], 10);

    const std::vector<int> cv{7, 8};
    auto cm = mdspan_using_data_and_size(cv);
    static_assert(std::is_same_v<decltype(cm)::element_type, const int>);
    EXPECT_EQ(cm.extent(0), 2u);
    EXPECT_EQ(cm[1], 8);

    span_test::SignedSizeBuffer b;
    EXPECT_EQ(mdspan_using_data_and_size(b).extent(0), 4u);
}

TEST(span, mdspan_from_data_size_stride)
{
    std::array<double, 6> a{0, 1, 2, 3, 4, 5};
    auto m = mdspan_from_data_size_stride(a.data(), 3, 2);
    static_assert(decltype(m)::rank() == 1);
    static_assert(std::is_same_v<decltype(m)::layout_type, std::layout_stride>);
    EXPECT_EQ(m.data_handle(), a.data());
    EXPECT_EQ(m.extent(0), 3u);
    EXPECT_EQ(m.stride(0), 2u);
    EXPECT_EQ(m[0], 0.0);
    EXPECT_EQ(m[1], 2.0);
    EXPECT_EQ(m[2], 4.0);
    m[2] = 40;
    EXPECT_EQ(a[4], 40.0);

    // Stride 1 is a plain contiguous view; starting from an offset pointer works.
    auto m1 = mdspan_from_data_size_stride(a.data() + 1, 2, 1);
    EXPECT_EQ(m1[0], 1.0);
    EXPECT_EQ(m1[1], 2.0);

    // The intended use (matlab::polyfit): a const view of every other element, e.g. one channel of interleaved data.
    const double* cp = a.data() + 1;
    std::mdspan<const double, std::dextents<std::size_t, 1>, std::layout_stride> cm =
      mdspan_from_data_size_stride(cp, 3, 2);
    EXPECT_EQ(cm[0], 1.0);
    EXPECT_EQ(cm[1], 3.0);
    EXPECT_EQ(cm[2], 5.0);

    auto empty = mdspan_from_data_size_stride(a.data(), 0, 2);
    EXPECT_EQ(empty.extent(0), 0u);
    EXPECT_TRUE(empty.empty());
}
