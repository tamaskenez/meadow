// Tests of the vendored std::inplace_vector implementation (detail/inplace_vector_impl.h), converted to gtest from the
// author's original tests. Only built when the standard library doesn't provide std::inplace_vector.
//
// Original header:
//
//     /// Test for inline_vector
//     ///
//     /// Most of the tests below are adapted from libc++: https://libcxx.llvm.org
//     /// under the following license:
//     //===----------------------------------------------------------------------===//
//     //
//     //                     The LLVM Compiler Infrastructure
//     //
//     // This file is dual licensed under the MIT and the University of Illinois Open
//     // Source Licenses. See LICENSE.TXT for details.
//     //
//     //===----------------------------------------------------------------------===//

#include "meadow/inplace_vector.h"

#ifndef __cpp_lib_inplace_vector

  #include <gtest/gtest.h>

  #include <algorithm>
  #include <compare>
  #include <cstdint>
  #include <iterator>
  #include <memory>
  #include <new>
  #include <string>
  #include <type_traits>
  #include <vector>

namespace inplace_vector_test
{
// The helper function templates below are also evaluated at compile time (see test_all), where gtest assertions can't
// be used. IV_CHECK fails the compilation in a constant evaluation and reports a gtest failure at run time.
static void report_check_failure(const char* file, int line, const char* expr)
{
    ADD_FAILURE_AT(file, line) << "IV_CHECK failed: " << expr;
}

constexpr void check_failed(const char* file, int line, const char* expr)
{
    if consteval {
        throw "IV_CHECK failed in a constant evaluation";
    } else {
        report_check_failure(file, line, expr);
    }
}

  #define IV_CHECK(...) \
      ((__VA_ARGS__) ? void(0) : ::inplace_vector_test::check_failed(__FILE__, __LINE__, #__VA_ARGS__))

template<class Exception, class F>
void expect_throws(F&& f, const char* file, int line)
{
    SCOPED_TRACE(testing::Message() << file << ":" << line);
    EXPECT_THROW(f(), Exception);
}

struct tint {
    std::size_t i;
    tint() = default;
    constexpr tint(tint const&) = default;
    constexpr tint(tint&&) = default;
    constexpr tint& operator=(tint const&) = default;
    constexpr tint& operator=(tint&&) = default;
    // FIXME: ~tint() = default;
    //        ^^^ adding this makes the class non-trivial in clang

    explicit constexpr tint(std::size_t j)
        : i(j)
    {
    }
    explicit operator std::size_t()
    {
        return i;
    }
};

static_assert(std::is_trivial<tint>{} && std::is_copy_constructible<tint>{} && std::is_move_constructible<tint>{});

  #ifdef __clang__
    #pragma clang diagnostic push
    // The virtual function in the final class is deliberate, see below.
    #pragma clang diagnostic ignored "-Wunknown-warning-option"
    #pragma clang diagnostic ignored "-Wunnecessary-virtual-specifier"
  #endif
struct moint final {
    std::size_t i = 0;
    moint() = default;
    moint(moint const&) = delete;
    moint& operator=(moint const&) = delete;
    moint(moint&&) = default;
    moint& operator=(moint&&) = default;
    ~moint() = default;
    explicit operator std::size_t()
    {
        return i;
    }
    explicit constexpr moint(std::size_t j)
        : i(j)
    {
    }
    // it seems that deleting the copy constructor is not enough to make
    // this non-trivial using libstdc++:
    virtual void foo() {}
    bool operator==(moint b)
    {
        return i == b.i;
    }
};

  #ifdef __clang__
    #pragma clang diagnostic pop
  #endif

static_assert(!std::is_trivial<moint>{} && !std::is_copy_constructible<moint>{} && std::is_move_constructible<moint>{});

class non_copyable
{
    int i_;
    double d_;

public:
    non_copyable(const non_copyable&) = delete;
    non_copyable& operator=(const non_copyable&) = delete;

    non_copyable(int i, double d)
        : i_(i)
        , d_(d)
    {
    }

    non_copyable(non_copyable&& a) noexcept
        : i_(a.i_)
        , d_(a.d_)
    {
        a.i_ = 0;
        a.d_ = 0;
    }

    non_copyable& operator=(non_copyable&& a) noexcept
    {
        i_ = a.i_;
        d_ = a.d_;
        a.i_ = 0;
        a.d_ = 0;
        return *this;
    }

    int geti() const
    {
        return i_;
    }
    double getd() const
    {
        return d_;
    }
};
} // namespace inplace_vector_test

// Explicit instantiations, they must be in an enclosing namespace of std.

template struct std::__iv_detail::__storage::__zero_sized<int>;
template struct std::__iv_detail::__storage::__trivial<int, 10>;
template struct std::__iv_detail::__storage::__non_trivial<std::unique_ptr<int>, 10>;

template struct std::__iv_detail::__storage::__zero_sized<const int>;
template struct std::__iv_detail::__storage::__trivial<const int, 10>;
template struct std::__iv_detail::__storage::__non_trivial<const std::unique_ptr<int>, 10>;

// empty:
template struct std::inplace_vector<int, 0>;

// trivial non-empty:
template struct std::inplace_vector<int, 1>;
template struct std::inplace_vector<int, 2>;
// The author also instantiates inplace_vector<const int, 3> and inplace_vector<const std::string, 3>. Their
// push_back/emplace_back construct elements with std::construct_at through a pointer to const, which C++23 forbids
// (LWG 3870): libc++ and MSVC's library reject it, so these instantiations are left out.

// non-trivial
template struct std::inplace_vector<std::string, 3>;

// move-only:
template struct std::inplace_vector<std::unique_ptr<int>, 3>;
template struct std::inplace_vector<const std::unique_ptr<int>, 3>;

template struct std::inplace_vector<inplace_vector_test::tint, 0>; // trivial empty
template struct std::inplace_vector<inplace_vector_test::tint, 1>; // trivial non-empty
template struct std::inplace_vector<inplace_vector_test::tint, 2>; // trivial non-empty
template struct std::inplace_vector<inplace_vector_test::tint, 3>; // trivial non-empty

// cannot explicitly instantiate the type for some types
// // non-trivial empty:
// template struct std::inplace_vector<moint, 0>;
// // non-trivial non-empty:
// template struct std::inplace_vector<moint, 1>;
// template struct std::inplace_vector<moint, 2>;
// template struct std::inplace_vector<moint, 3>;

namespace inplace_vector_test
{
template<typename T, std::size_t N>
using vector = std::inplace_vector<T, N>;

template<typename T, std::size_t N>
constexpr void test_il_constructor()
{
    auto v = [] {
        switch (N) {
        case 0: {
            const vector<T, N> x{};
            return x;
        }
        case 1: {
            const vector<T, N> x({0});
            return x;
        }
        case 10: {
            const vector<T, N> x({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
            return x;
        }
        default:
            IV_CHECK(false);
            return vector<T, N>{};
        }
    }();
    IV_CHECK(v.size() == N);
    for (size_t i = 0; i < N; ++i) {
        IV_CHECK(v[i] == T(i));
    }
    IV_CHECK(11 > N);
    if !consteval {
        expect_throws<std::bad_alloc>(
          [&] {
              const vector<T, N> x({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
          },
          __FILE__,
          __LINE__
        );
    }
}

template<typename T, std::size_t N>
constexpr void test_il_assignment()
{
    auto v = [] {
        switch (N) {
        case 0: {
            const vector<T, N> x = {};
            return x;
        }
        case 1: {
            const vector<T, N> x = {0};
            return x;
        }
        case 10: {
            const vector<T, N> x = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
            return x;
        }
        default:
            IV_CHECK(false);
            return vector<T, N>{};
        }
    }();
    IV_CHECK(v.size() == N);
    for (size_t i = 0; i < N; ++i) {
        IV_CHECK(v[i] == T(i));
    }
    if !consteval {
        expect_throws<std::bad_alloc>(
          [&] {
              [[maybe_unused]] const vector<T, N> x = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
          },
          __FILE__,
          __LINE__
        );
    }
}

template<typename T, std::size_t N>
constexpr void test_default_constructor()
{
    vector<T, N> v;
    IV_CHECK(v.size() == 0);
    IV_CHECK(v.empty());
    IV_CHECK(v.capacity() == N);
}

template<typename T, std::size_t N>
constexpr void test_default_constructor_bounds_and_contiguous_iterators(std::size_t sz)
{
    IV_CHECK(sz <= N);
    vector<T, N> v(sz);
    IV_CHECK(v.size() == sz);
    IV_CHECK(v.max_size() == N);
    IV_CHECK(v.capacity() == N);
    for (std::size_t i = 0; i != sz; ++i) {
        IV_CHECK(v[i] == T{});
    }
    for (std::size_t i = 0; i < v.size(); ++i) { // contiguous
        const auto d = static_cast<std::ptrdiff_t>(i);
        IV_CHECK(*(v.begin() + d) == *(std::addressof(*v.begin()) + d));
        IV_CHECK(*(v.cbegin() + d) == *(std::addressof(*v.cbegin()) + d));
        IV_CHECK(*(v.rbegin() + d) == *(std::addressof(*v.rbegin()) - d));
        IV_CHECK(*(v.crbegin() + d) == *(std::addressof(*v.crbegin()) - d));
    }
    // iterators
    if (v.size() == 0) {
        IV_CHECK(v.empty());
        IV_CHECK(v.begin() == v.end());
        IV_CHECK(v.cbegin() == v.cend());
        IV_CHECK(v.rbegin() == v.rend());
        IV_CHECK(v.crbegin() == v.crend());
    } else {
        const auto size = static_cast<std::ptrdiff_t>(v.size());
        IV_CHECK(!v.empty());
        IV_CHECK(v.begin() != v.end());
        IV_CHECK(v.cbegin() != v.cend());
        IV_CHECK(v.rbegin() != v.rend());
        IV_CHECK(v.crbegin() != v.crend());
        IV_CHECK(std::distance(v.begin(), v.end()) == size);
        IV_CHECK(std::distance(v.cbegin(), v.cend()) == size);
        IV_CHECK(std::distance(v.rbegin(), v.rend()) == size);
        IV_CHECK(std::distance(v.crbegin(), v.crend()) == size);
        IV_CHECK(v.back() == T{});
        IV_CHECK(v.front() == T{});
    }
}

template<typename T, std::size_t N>
constexpr void test_iterators()
{
    { // N3644 testing
        using C = vector<T, N>;
        typename C::iterator ii1{}, ii2{};
        typename C::iterator ii4 = ii1;
        typename C::const_iterator cii{};
        IV_CHECK(ii1 == ii2);
        IV_CHECK(ii1 == ii4);

        IV_CHECK(!(ii1 != ii2));

        IV_CHECK((ii1 == cii));
        IV_CHECK((cii == ii1));
        IV_CHECK(!(ii1 != cii));
        IV_CHECK(!(cii != ii1));
        IV_CHECK(!(ii1 < cii));
        IV_CHECK(!(cii < ii1));
        IV_CHECK((ii1 <= cii));
        IV_CHECK((cii <= ii1));
        IV_CHECK(!(ii1 > cii));
        IV_CHECK(!(cii > ii1));
        IV_CHECK((ii1 >= cii));
        IV_CHECK((cii >= ii1));
        IV_CHECK((cii - ii1) == 0);
        IV_CHECK((ii1 - cii) == 0);
    }
}

template<typename T, std::size_t N>
constexpr void test_constructor_input_iterators()
{
    IV_CHECK(N < 11);
    const T t[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    using C = vector<T, N>;
    C c(std::begin(t), std::begin(t) + N);
    IV_CHECK(c.size() == N);
    IV_CHECK(std::equal(std::begin(t), std::begin(t) + N, std::begin(c), std::end(c)));

    for (typename C::iterator i = c.begin(); i != c.end(); ++i) {
        auto idx = i - c.begin();
        auto o = t[idx];
        IV_CHECK(*i == o);
        *i = 2 * o;
        IV_CHECK(*i == (2 * o));
        IV_CHECK(std::distance(c.begin(), i) == idx);
        IV_CHECK(std::distance(i, c.end()) == static_cast<std::ptrdiff_t>(c.size()) - idx);
    }
}

template<typename T, std::size_t N>
constexpr bool test_all_()
{
    test_il_constructor<T, N>();
    test_il_assignment<T, N>();
    test_default_constructor<T, N>();
    for (size_t i = 0; i < N; ++i) {
        test_default_constructor_bounds_and_contiguous_iterators<T, N>(i);
    }
    test_iterators<T, N>();
    test_constructor_input_iterators<T, N>();
    return true;
}

template<typename T, std::size_t N>
void test_all()
{
    constexpr bool ct = test_all_<T, N>();
    static_assert(ct, "CONSTEXPR TESTS FAILED");
    test_all_<T, N>();
}

// Compile-time tests.

namespace storage
{
using std::__iv_detail::__storage::__non_trivial;
using std::__iv_detail::__storage::__trivial;
using std::__iv_detail::__storage::__zero_sized;
using std::__iv_detail::__storage::_t;

static_assert(std::is_same<_t<int, 0>, __zero_sized<int>>{});
static_assert(std::is_same<_t<int, 10>, __trivial<int, 10>>{});
static_assert(std::is_same<_t<std::unique_ptr<int>, 10>, __non_trivial<std::unique_ptr<int>, 10>>{});
} // namespace storage

static_assert(sizeof(vector<int, 0>) == 1);
static_assert(vector<int, 0>{}.size() == std::size_t{0});

// Run-time tests.

TEST(inplace_vector, all_int_0)
{
    test_all<int, 0>();
}

TEST(inplace_vector, all_int_1)
{
    test_all<int, 1>();
}

TEST(inplace_vector, all_int_10)
{
    test_all<int, 10>();
}

TEST(inplace_vector, capacity)
{
    vector<int, 10> a;
    static_assert(a.capacity() == std::size_t(10));
    EXPECT_TRUE(a.empty());
    for (std::size_t i = 0; i != 10; ++i) {
        a.push_back(0);
    }
    static_assert(a.capacity() == std::size_t(10));
    EXPECT_EQ(a.size(), std::size_t(10));
    EXPECT_FALSE(a.empty());
    EXPECT_THROW(a.push_back(0), std::bad_alloc);
    EXPECT_EQ(a.try_push_back(0), nullptr);
}

TEST(inplace_vector, resize_copyable)
{
    using Copyable = int;
    vector<Copyable, 10> a(std::size_t(10), 5);
    EXPECT_EQ(a.size(), std::size_t(10));
    static_assert(a.capacity() == std::size_t(10));
    for (std::size_t i = 0; i != 10; ++i) {
        EXPECT_EQ(a[i], 5);
    }
    a.resize(5);
    EXPECT_EQ(a.size(), std::size_t(5));

    static_assert(a.capacity() == std::size_t(10));
    a.resize(9);
    EXPECT_EQ(a[4], 5);
    for (std::size_t i = 5; i != 9; ++i) {
        EXPECT_EQ(a[i], 0);
    }
    EXPECT_EQ(a.size(), std::size_t(9));
    static_assert(a.capacity() == std::size_t(10));
    a.resize(10, 3);
    EXPECT_EQ(a[4], 5);
    EXPECT_EQ(a[8], 0);
    EXPECT_EQ(a[9], 3);
    EXPECT_EQ(a.size(), std::size_t(10));
    static_assert(a.capacity() == std::size_t(10));
    a.resize(5, 2);
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(a[i], 5);
    }
    EXPECT_THROW(a.resize(12), std::bad_alloc);
}

TEST(inplace_vector, resize_move_only)
{
    using MoveOnly = std::unique_ptr<int>;
    vector<MoveOnly, 10> a(10);
    EXPECT_EQ(a.size(), std::size_t(10));
    static_assert(a.capacity() == std::size_t(10));
    a.resize(5);
    EXPECT_EQ(a.size(), std::size_t(5));
    static_assert(a.capacity() == std::size_t(10));
    a.resize(9);
    EXPECT_EQ(a.size(), std::size_t(9));
    static_assert(a.capacity() == std::size_t(10));
}

TEST(inplace_vector, resize_value)
{
    using Copyable = int;
    vector<Copyable, 10> a(std::size_t(10));
    EXPECT_EQ(a.size(), std::size_t(10));
    static_assert(a.capacity() == std::size_t(10));
    for (std::size_t i = 0; i != 10; ++i) {
        EXPECT_EQ(a[i], 0);
    }
    a.resize(5);
    EXPECT_EQ(a.size(), std::size_t(5));
    static_assert(a.capacity() == std::size_t(10));
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(a[i], 0);
    }
    a.resize(9, 5);
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(a[i], 0);
    }
    for (std::size_t i = 5; i != 9; ++i) {
        EXPECT_EQ(a[i], 5);
    }
    EXPECT_EQ(a.size(), std::size_t(9));
    static_assert(a.capacity() == std::size_t(10));
    a.resize(10, 3);
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(a[i], 0);
    }
    for (std::size_t i = 5; i != 9; ++i) {
        EXPECT_EQ(a[i], 5);
    }
    EXPECT_EQ(a[9], 3);
    EXPECT_EQ(a.size(), std::size_t(10));
    static_assert(a.capacity() == std::size_t(10));
}

TEST(inplace_vector, assign_copy)
{
    vector<int, 3> a = {0, 1, 2};
    EXPECT_EQ(a.size(), std::size_t{3});
    vector<int, 3> b;
    EXPECT_EQ(b.size(), std::size_t{0});
    b = a;
    EXPECT_EQ(b.size(), std::size_t{3});
    EXPECT_TRUE(std::equal(std::begin(a), std::end(a), std::begin(b), std::end(b)));
}

TEST(inplace_vector, copy_construct)
{
    vector<int, 3> a = {0, 1, 2};
    EXPECT_EQ(a.size(), std::size_t{3});
    vector<int, 3> b(a);
    EXPECT_EQ(b.size(), std::size_t{3});
    EXPECT_TRUE(std::equal(std::begin(a), std::end(a), std::begin(b), std::end(b)));
}

TEST(inplace_vector, assign_move)
{
    using MoveOnly = std::unique_ptr<int>;
    vector<MoveOnly, 3> a(3);
    EXPECT_EQ(a.size(), std::size_t{3});
    vector<MoveOnly, 3> b;
    EXPECT_EQ(b.size(), std::size_t{0});
    b = std::move(a);
    EXPECT_EQ(b.size(), std::size_t{3});
    EXPECT_EQ(a.size(), std::size_t{3}); // NOLINT(bugprone-use-after-move): moved-from elements remain.
}

TEST(inplace_vector, move_construct)
{
    using MoveOnly = std::unique_ptr<int>;
    vector<MoveOnly, 3> a(3);
    EXPECT_EQ(a.size(), std::size_t{3});
    vector<MoveOnly, 3> b(std::move(a));
    EXPECT_EQ(b.size(), std::size_t{3});
    EXPECT_EQ(a.size(), std::size_t{3}); // NOLINT(bugprone-use-after-move): moved-from elements remain.
}

TEST(inplace_vector, old_tests)
{
    using vec_t = vector<int, 5>;
    vec_t vec1(5);
    vec1[0] = 0;
    vec1[1] = 1;
    vec1[2] = 2;
    vec1[3] = 3;
    vec1[4] = 4;
    {
        vec_t vec2;
        vec2.push_back(5);
        vec2.push_back(6);
        vec2.push_back(7);
        vec2.push_back(8);
        vec2.push_back(9);
        EXPECT_EQ(vec1[0], 0);
        EXPECT_EQ(vec1[4], 4);
        EXPECT_EQ(vec2[0], 5);
        EXPECT_EQ(vec2[4], 9);
    }
    {
        vec_t vec2;
        vec2.try_push_back(5);
        vec2.try_push_back(6);
        vec2.try_push_back(7);
        vec2.try_push_back(8);
        vec2.try_push_back(9);
        EXPECT_EQ(vec1[0], 0);
        EXPECT_EQ(vec1[4], 4);
        EXPECT_EQ(vec2[0], 5);
        EXPECT_EQ(vec2[4], 9);
    }
    {
        vec_t vec2;
        vec2.unchecked_push_back(5);
        vec2.unchecked_push_back(6);
        vec2.unchecked_push_back(7);
        vec2.unchecked_push_back(8);
        vec2.unchecked_push_back(9);
        EXPECT_EQ(vec1[0], 0);
        EXPECT_EQ(vec1[4], 4);
        EXPECT_EQ(vec2[0], 5);
        EXPECT_EQ(vec2[4], 9);
    }
    {
        auto vec2 = vec1;
        EXPECT_EQ(vec2[0], 0);
        EXPECT_EQ(vec2[4], 4);
        EXPECT_EQ(vec1[0], 0);
        EXPECT_EQ(vec1[4], 4);
    }
    {
        int count_ = 0;
        for (auto i : vec1) {
            EXPECT_EQ(i, count_);
            count_++;
        }
    }
    {
        std::vector<int> vec2(5);
        vec2[0] = 4;
        vec2[1] = 3;
        vec2[2] = 2;
        vec2[3] = 1;
        vec2[4] = 0;
        vec_t vec(vec2.size());
        std::copy(std::begin(vec2), std::end(vec2), std::begin(vec));
        int count_ = 4;
        for (auto i : vec) {
            EXPECT_EQ(i, count_);
            count_--;
        }
    }
}

TEST(inplace_vector, back_and_front)
{
    using C = vector<int, 2>;
    C c(1);
    EXPECT_EQ(c.back(), 0);
    EXPECT_EQ(c.front(), 0);
    EXPECT_EQ(c[0], 0);
    c.clear();
    int one = 1;
    c.push_back(one);
    EXPECT_EQ(c.back(), 1);
    EXPECT_EQ(c.front(), 1);
    EXPECT_EQ(c[0], 1);
    EXPECT_EQ(c.size(), 1u);
    c.push_back(2);
    EXPECT_EQ(c.back(), 2);
    EXPECT_EQ(c.front(), 1);
    EXPECT_EQ(c[0], 1);
    EXPECT_EQ(c[1], 2);
    EXPECT_EQ(c.size(), 2u);
    c.pop_back();
    EXPECT_EQ(c.front(), 1);
    EXPECT_EQ(c[0], 1);
    EXPECT_EQ(c.back(), 1);
    c.pop_back();
    EXPECT_TRUE(c.empty());
}

TEST(inplace_vector, const_back)
{
    using C = vector<int, 2>;
    constexpr C c(1);
    static_assert(c.back() == 0);
    static_assert(c.front() == 0);
    static_assert(c[0] == 0);
    static_assert(c.size() == 1);
}

TEST(inplace_vector, swap_same_type)
{
    using C = vector<int, 5>;
    C c0(3, 5);
    C c1(5, 1);
    C c2(0);
    EXPECT_EQ(c0.size(), std::size_t(3));
    EXPECT_EQ(c1.size(), std::size_t(5));
    EXPECT_EQ(c2.size(), std::size_t(0));
    for (std::size_t i = 0; i != 3; ++i) {
        EXPECT_EQ(c0[i], 5);
    }
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(c1[i], 1);
    }
    c0.swap(c1);
    EXPECT_EQ(c0.size(), std::size_t(5));
    EXPECT_EQ(c1.size(), std::size_t(3));
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(c0[i], 1);
    }
    for (std::size_t i = 0; i != 3; ++i) {
        EXPECT_EQ(c1[i], 5);
    }
    c2.swap(c1);
    EXPECT_EQ(c1.size(), std::size_t(0));
    EXPECT_EQ(c2.size(), std::size_t(3));
    for (std::size_t i = 0; i != 3; ++i) {
        EXPECT_EQ(c2[i], 5);
    }
}

TEST(inplace_vector, std_swap_same_type)
{
    using C = vector<int, 5>;
    C c0(3, 5);
    C c1(5, 1);
    C c2(0);
    EXPECT_EQ(c0.size(), std::size_t(3));
    EXPECT_EQ(c1.size(), std::size_t(5));
    EXPECT_EQ(c2.size(), std::size_t(0));
    for (std::size_t i = 0; i != 3; ++i) {
        EXPECT_EQ(c0[i], 5);
    }
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(c1[i], 1);
    }
    std::swap(c0, c1);
    EXPECT_EQ(c0.size(), std::size_t(5));
    EXPECT_EQ(c1.size(), std::size_t(3));
    for (std::size_t i = 0; i != 5; ++i) {
        EXPECT_EQ(c0[i], 1);
    }
    for (std::size_t i = 0; i != 3; ++i) {
        EXPECT_EQ(c1[i], 5);
    }
    std::swap(c2, c1);
    EXPECT_EQ(c1.size(), std::size_t(0));
    EXPECT_EQ(c2.size(), std::size_t(3));
    for (std::size_t i = 0; i != 3; ++i) {
        EXPECT_EQ(c2[i], 5);
    }
}

TEST(inplace_vector, data)
{
    constexpr vector<int, 5> v;
    static_assert(v.data() != nullptr);

    constexpr vector<int, 0> v0;
    static_assert(v0.data() == nullptr);
}

TEST(inplace_vector, emplace)
{
    {
        vector<non_copyable, 3> c;
        vector<non_copyable, 3>::iterator i = c.emplace(c.cbegin(), 2, 3.5);
        EXPECT_EQ(i, c.begin());
        EXPECT_EQ(c.size(), 1u);
        EXPECT_EQ(c.front().geti(), 2);
        EXPECT_EQ(c.front().getd(), 3.5);
        i = c.emplace(c.cend(), 3, 4.5);
        EXPECT_EQ(i, c.end() - 1);
        EXPECT_EQ(c.size(), 2u);
        EXPECT_EQ(c.front().geti(), 2);
        EXPECT_EQ(c.front().getd(), 3.5);
        EXPECT_EQ(c.back().geti(), 3);
        EXPECT_EQ(c.back().getd(), 4.5);
        i = c.emplace(c.cbegin() + 1, 4, 6.5);
        EXPECT_EQ(i, c.begin() + 1);
        EXPECT_EQ(c.size(), 3u);
        EXPECT_EQ(c.front().geti(), 2);
        EXPECT_EQ(c.front().getd(), 3.5);
        EXPECT_EQ(c[1].geti(), 4);
        EXPECT_EQ(c[1].getd(), 6.5);
        EXPECT_EQ(c.back().geti(), 3);
        EXPECT_EQ(c.back().getd(), 4.5);
        EXPECT_THROW(c.emplace(c.cbegin(), 2, 3.5), std::bad_alloc);
    }
    {
        vector<non_copyable, 3> c;
        vector<non_copyable, 3>::iterator i = c.emplace(c.cbegin(), 2, 3.5);
        EXPECT_EQ(i, c.begin());
        EXPECT_EQ(c.size(), 1u);
        EXPECT_EQ(c.front().geti(), 2);
        EXPECT_EQ(c.front().getd(), 3.5);
        i = c.emplace(c.cend(), 3, 4.5);
        EXPECT_EQ(i, c.end() - 1);
        EXPECT_EQ(c.size(), 2u);
        EXPECT_EQ(c.front().geti(), 2);
        EXPECT_EQ(c.front().getd(), 3.5);
        EXPECT_EQ(c.back().geti(), 3);
        EXPECT_EQ(c.back().getd(), 4.5);
        i = c.emplace(c.cbegin() + 1, 4, 6.5);
        EXPECT_EQ(i, c.begin() + 1);
        EXPECT_EQ(c.size(), 3u);
        EXPECT_EQ(c.front().geti(), 2);
        EXPECT_EQ(c.front().getd(), 3.5);
        EXPECT_EQ(c[1].geti(), 4);
        EXPECT_EQ(c[1].getd(), 6.5);
        EXPECT_EQ(c.back().geti(), 3);
        EXPECT_EQ(c.back().getd(), 4.5);
    }
}

TEST(inplace_vector, emplace_back)
{
    vector<non_copyable, 2> c;
    c.emplace_back(2, 3.5);
    EXPECT_EQ(c.size(), 1u);
    EXPECT_EQ(c.front().geti(), 2);
    EXPECT_EQ(c.front().getd(), 3.5);
    c.emplace_back(3, 4.5);
    EXPECT_EQ(c.size(), 2u);
    EXPECT_EQ(c.front().geti(), 2);
    EXPECT_EQ(c.front().getd(), 3.5);
    EXPECT_EQ(c.back().geti(), 3);
    EXPECT_EQ(c.back().getd(), 4.5);
    EXPECT_THROW(c.emplace_back(2, 3.5), std::bad_alloc);
}

TEST(inplace_vector, try_emplace_back)
{
    vector<non_copyable, 2> c;
    EXPECT_EQ(std::to_address(c.begin()), c.try_emplace_back(2, 3.5));
    EXPECT_EQ(c.size(), 1u);
    EXPECT_EQ(c.front().geti(), 2);
    EXPECT_EQ(c.front().getd(), 3.5);
    EXPECT_EQ(std::to_address(c.begin() + 1), c.try_emplace_back(3, 4.5));
    EXPECT_EQ(c.size(), 2u);
    EXPECT_EQ(c.front().geti(), 2);
    EXPECT_EQ(c.front().getd(), 3.5);
    EXPECT_EQ(c.back().geti(), 3);
    EXPECT_EQ(c.back().getd(), 4.5);
    EXPECT_EQ(c.try_emplace_back(2, 3.5), nullptr);
}

TEST(inplace_vector, unchecked_emplace_back)
{
    vector<non_copyable, 2> c;
    EXPECT_EQ(std::to_address(c.begin()), &c.unchecked_emplace_back(2, 3.5));
    EXPECT_EQ(c.size(), 1u);
    EXPECT_EQ(c.front().geti(), 2);
    EXPECT_EQ(c.front().getd(), 3.5);
    EXPECT_EQ(std::to_address(c.begin() + 1), &c.unchecked_emplace_back(3, 4.5));
    EXPECT_EQ(c.size(), 2u);
    EXPECT_EQ(c.front().geti(), 2);
    EXPECT_EQ(c.front().getd(), 3.5);
    EXPECT_EQ(c.back().geti(), 3);
    EXPECT_EQ(c.back().getd(), 4.5);
}

TEST(inplace_vector, emplace_extra)
{
    // The original test has this block twice.
    vector<int, 4> v;
    v = {1, 2, 3};
    v.emplace(v.begin(), v.back());
    EXPECT_EQ(v[0], 3);
}

TEST(inplace_vector, erase)
{
    int a1[] = {1, 2, 3};
    vector<int, 4> l1(a1, a1 + 3);
    EXPECT_EQ(l1.size(), 3u);
    vector<int, 4>::const_iterator i = l1.begin();
    ++i;
    vector<int, 4>::iterator j = l1.erase(i);
    EXPECT_EQ(l1.size(), 2u);
    EXPECT_EQ(std::distance(l1.begin(), l1.end()), 2);
    EXPECT_EQ(*j, 3);
    EXPECT_EQ(*l1.begin(), 1);
    EXPECT_EQ(*std::next(l1.begin()), 3);
    j = l1.erase(j);
    EXPECT_EQ(j, l1.end());
    EXPECT_EQ(l1.size(), 1u);
    EXPECT_EQ(std::distance(l1.begin(), l1.end()), 1);
    EXPECT_EQ(*l1.begin(), 1);
    j = l1.erase(l1.begin());
    EXPECT_EQ(j, l1.end());
    EXPECT_TRUE(l1.empty());
    EXPECT_EQ(std::distance(l1.begin(), l1.end()), 0);
}

TEST(inplace_vector, erase_iter_iter)
{
    int a1[] = {1, 2, 3};
    using vec_t = vector<int, 5>;
    {
        vec_t l1(a1, a1 + 3);
        vec_t::iterator i = l1.erase(l1.cbegin(), l1.cbegin());
        EXPECT_EQ(l1.size(), 3u);
        EXPECT_EQ(std::distance(l1.cbegin(), l1.cend()), 3);
        EXPECT_EQ(i, l1.begin());
    }
    {
        vec_t l1(a1, a1 + 3);
        vec_t::iterator i = l1.erase(l1.cbegin(), std::next(l1.cbegin()));
        EXPECT_EQ(l1.size(), 2u);
        EXPECT_EQ(std::distance(l1.cbegin(), l1.cend()), 2);
        EXPECT_EQ(i, l1.begin());
        EXPECT_EQ(l1, vec_t(a1 + 1, a1 + 3));
    }
    {
        vec_t l1(a1, a1 + 3);
        vec_t::iterator i = l1.erase(l1.cbegin(), std::next(l1.cbegin(), 2));
        EXPECT_EQ(l1.size(), 1u);
        EXPECT_EQ(std::distance(l1.cbegin(), l1.cend()), 1);
        EXPECT_EQ(i, l1.begin());
        EXPECT_EQ(l1, vec_t(a1 + 2, a1 + 3));
    }
    {
        vec_t l1(a1, a1 + 3);
        vec_t::iterator i = l1.erase(l1.cbegin(), std::next(l1.cbegin(), 3));
        EXPECT_TRUE(l1.empty());
        EXPECT_EQ(std::distance(l1.cbegin(), l1.cend()), 0);
        EXPECT_EQ(i, l1.begin());
    }
    {
        vector<vec_t, 3> outer(2, vec_t(1));
        outer.erase(outer.begin(), outer.begin());
        EXPECT_EQ(outer.size(), 2u);
        EXPECT_EQ(outer[0].size(), 1u);
        EXPECT_EQ(outer[1].size(), 1u);
    }
}

TEST(inplace_vector, insert_init_list)
{
    vector<int, 15> d(10, 1);
    vector<int, 15>::iterator i = d.insert(d.cbegin() + 2, {3, 4, 5, 6});
    EXPECT_EQ(d.size(), 14u);
    EXPECT_EQ(i, d.begin() + 2);
    EXPECT_EQ(d[0], 1);
    EXPECT_EQ(d[1], 1);
    EXPECT_EQ(d[2], 3);
    EXPECT_EQ(d[3], 4);
    EXPECT_EQ(d[4], 5);
    EXPECT_EQ(d[5], 6);
    EXPECT_EQ(d[6], 1);
    EXPECT_EQ(d[7], 1);
    EXPECT_EQ(d[8], 1);
    EXPECT_EQ(d[9], 1);
    EXPECT_EQ(d[10], 1);
    EXPECT_EQ(d[11], 1);
    EXPECT_EQ(d[12], 1);
    EXPECT_EQ(d[13], 1);
    EXPECT_THROW(d.insert(d.cbegin(), {2, 3, 4, 5}), std::bad_alloc);
}

TEST(inplace_vector, insert_iter_iter)
{
    {
        vector<int, 120> v(100);
        int a[] = {1, 2, 3, 4, 5};
        const std::size_t n = sizeof(a) / sizeof(a[0]);
        vector<int, 120>::iterator i = v.insert(v.cbegin() + 10, (a + 0), (a + n));
        EXPECT_EQ(v.size(), 100 + n);
        EXPECT_EQ(i, v.begin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j) {
            EXPECT_EQ(v[j], 0);
        }
        for (std::size_t k = 0; k < n; ++j, ++k) {
            EXPECT_EQ(v[j], a[k]);
        }
        for (; j < 105; ++j) {
            EXPECT_EQ(v[j], 0);
        }
    }
    {
        vector<int, 120> v(100);
        size_t sz = v.size();
        int a[] = {1, 2, 3, 4, 5};
        const unsigned n = sizeof(a) / sizeof(a[0]);
        vector<int, 120>::iterator i = v.insert(v.cbegin() + 10, (a + 0), (a + n));
        EXPECT_EQ(v.size(), sz + n);
        EXPECT_EQ(i, v.begin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j) {
            EXPECT_EQ(v[j], 0);
        }
        for (std::size_t k = 0; k < n; ++j, ++k) {
            EXPECT_EQ(v[j], a[k]);
        }
        for (; j < v.size(); ++j) {
            EXPECT_EQ(v[j], 0);
        }
    }
}

TEST(inplace_vector, insert_iter_rvalue)
{
    // moint::operator== is non-const, it can't be used with EXPECT_EQ.
    vector<moint, 103> v(100);
    vector<moint, 103>::iterator i = v.insert(v.cbegin() + 10, moint(3));
    EXPECT_EQ(v.size(), 101u);
    EXPECT_EQ(i, v.begin() + 10);
    std::size_t j;
    for (j = 0; j < 10; ++j) {
        EXPECT_TRUE(v[j] == moint());
    }
    EXPECT_TRUE(v[j] == moint(3));
    for (++j; j < 101; ++j) {
        EXPECT_TRUE(v[j] == moint());
    }
}

TEST(inplace_vector, insert_iter_size)
{
    {
        vector<int, 130> v(100);
        vector<int, 130>::iterator i = v.insert(v.cbegin() + 10, 5, 1);
        EXPECT_EQ(v.size(), 105u);
        EXPECT_EQ(i, v.begin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j) {
            EXPECT_EQ(v[j], 0);
        }
        for (; j < 15; ++j) {
            EXPECT_EQ(v[j], 1);
        }
        for (++j; j < 105; ++j) {
            EXPECT_EQ(v[j], 0);
        }
    }
    // The original test has this block twice.
    {
        vector<int, 130> v(100);
        size_t sz = v.size();
        vector<int, 130>::iterator i = v.insert(v.cbegin() + 10, 5, 1);
        EXPECT_EQ(v.size(), sz + 5);
        EXPECT_EQ(i, v.begin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j) {
            EXPECT_EQ(v[j], 0);
        }
        for (; j < 15; ++j) {
            EXPECT_EQ(v[j], 1);
        }
        for (++j; j < v.size(); ++j) {
            EXPECT_EQ(v[j], 0);
        }
    }
}

TEST(inplace_vector, insert_iter_value)
{
    {
        vector<int, 130> v(100);
        vector<int, 130>::iterator i = v.insert(v.cbegin() + 10, 1);
        EXPECT_EQ(v.size(), 101u);
        EXPECT_EQ(i, v.begin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j) {
            EXPECT_EQ(v[j], 0);
        }
        EXPECT_EQ(v[j], 1);
        for (++j; j < 101; ++j) {
            EXPECT_EQ(v[j], 0);
        }
    }
    {
        vector<int, 130> v(100);
        size_t sz = v.size();
        vector<int, 130>::iterator i = v.insert(v.cbegin() + 10, 1);
        EXPECT_EQ(v.size(), sz + 1);
        EXPECT_EQ(i, v.begin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j) {
            EXPECT_EQ(v[j], 0);
        }
        EXPECT_EQ(v[j], 1);
        for (++j; j < v.size(); ++j) {
            EXPECT_EQ(v[j], 0);
        }
    }
    {
        vector<int, 130> v(100);
        v.pop_back();
        v.pop_back(); // force no reallocation
        size_t sz = v.size();
        vector<int, 130>::iterator i = v.insert(v.cbegin() + 10, 1);
        EXPECT_EQ(v.size(), sz + 1);
        EXPECT_EQ(i, v.begin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j) {
            EXPECT_EQ(v[j], 0);
        }
        EXPECT_EQ(v[j], 1);
        for (++j; j < v.size(); ++j) {
            EXPECT_EQ(v[j], 0);
        }
    }
}

// moint::operator== is non-const, it can't be used with EXPECT_EQ.
template<std::size_t N>
void expect_elements_equal_to_indices(vector<moint, N>& c)
{
    for (std::size_t j = 0; j < c.size(); ++j) {
        EXPECT_TRUE(c[j] == moint(j)) << "j = " << j;
    }
}

TEST(inplace_vector, push_back_move_only)
{
    vector<moint, 6> c;
    for (std::size_t k = 0; k < 5; ++k) {
        c.push_back(moint(k));
        EXPECT_EQ(c.size(), k + 1);
        expect_elements_equal_to_indices(c);
    }
}

TEST(inplace_vector, try_push_back_move_only)
{
    vector<moint, 6> c;
    for (std::size_t k = 0; k < 5; ++k) {
        auto i = c.try_push_back(moint(k));
        EXPECT_EQ(c.size(), k + 1);
        EXPECT_EQ(std::to_address(c.begin() + static_cast<std::ptrdiff_t>(k)), i);
        expect_elements_equal_to_indices(c);
    }
}

TEST(inplace_vector, unchecked_push_back_move_only)
{
    vector<moint, 6> c;
    for (std::size_t k = 0; k < 5; ++k) {
        auto i = &c.unchecked_push_back(moint(k));
        EXPECT_EQ(c.size(), k + 1);
        EXPECT_EQ(std::to_address(c.begin() + static_cast<std::ptrdiff_t>(k)), i);
        expect_elements_equal_to_indices(c);
    }
}

// Comparisons are not in the author's tests. They follow the standard: == compares sizes and elements, <=> is
// lexicographic (synth-three-way). Both are constrained on the element type.
namespace comparison
{
// Only operator<, as in the standard's synth-three-way fallback.
struct less_only {
    int v;
    friend constexpr bool operator<(const less_only& a, const less_only& b)
    {
        return a.v < b.v;
    }
};
static_assert(!std::equality_comparable<vector<tint, 3>>);
static_assert(!std::three_way_comparable<vector<tint, 3>>);
static_assert(std::equality_comparable<vector<int, 3>>);
static_assert(std::is_same_v<std::compare_three_way_result_t<vector<int, 3>>, std::strong_ordering>);
static_assert(std::is_same_v<std::compare_three_way_result_t<vector<double, 3>>, std::partial_ordering>);
static_assert(std::is_same_v<std::compare_three_way_result_t<vector<less_only, 3>>, std::weak_ordering>);
static_assert(!std::equality_comparable<vector<less_only, 3>>);

constexpr bool lexicographic()
{
    using V = vector<int, 4>;
    return (V{1, 2} <=> V{1, 2}) == 0 && V{1, 2} == V{1, 2} && V{1, 2} != V{1, 3} && V{1, 2} != V{1, 2, 0} && V{} == V{}
        && V{} < V{0}                             // Element order decides before size.
        && V{1, 2, 3} < V{2} && V{2} > V{1, 2, 3} // A prefix is less.
        && V{1, 2} < V{1, 2, 0}                   // The first difference decides.
        && V{2, 3} > V{1, 5} && V{1, 5} < V{2, 3} && V{1, 5, 0} > V{1, 4, 9} && V{3, 1} >= V{3, 1}
        && V{3, 1} <= V{3, 1};
}
static_assert(lexicographic());
} // namespace comparison

// The hidden friend swap exists only for movable element types (like the member swap).
static_assert(std::is_swappable_v<vector<int, 3>>);
static_assert(std::is_swappable_v<vector<std::unique_ptr<int>, 3>>);
static_assert(!std::is_swappable_v<vector<const std::unique_ptr<int>, 3>>);

TEST(inplace_vector, comparison)
{
    EXPECT_TRUE(comparison::lexicographic());

    vector<std::string, 3> a{"a", "b"}, b{"a", "c"}, c{"b"};
    EXPECT_TRUE(a < b);
    EXPECT_TRUE(b < c);
    EXPECT_TRUE(a == (vector<std::string, 3>{"a", "b"}));
    EXPECT_EQ(a <=> b, std::strong_ordering::less);

    using L = comparison::less_only;
    vector<L, 3> l1{L{1}, L{2}}, l2{L{1}, L{3}};
    EXPECT_EQ(l1 <=> l2, std::weak_ordering::less);
    EXPECT_EQ(l2 <=> l1, std::weak_ordering::greater);
    EXPECT_EQ(l1 <=> l1, std::weak_ordering::equivalent);

    vector<double, 2> d1{1.0, NAN}, d2{1.0, 2.0};
    EXPECT_EQ(d1 <=> d2, std::partial_ordering::unordered);
    EXPECT_FALSE(d1 == d1);
}
} // namespace inplace_vector_test

  #undef IV_CHECK

#endif // __cpp_lib_inplace_vector
