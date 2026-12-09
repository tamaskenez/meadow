#pragma once

#if MEADOW_HAS_STD_FORMAT_AND_PRINT == 0
  #include "compat.h"
#endif

#include "detail/float_to_int_cast_core.h"

#if MEADOW_HAS_ABSL == 1
  #include <absl/cleanup/cleanup.h>
  #include <absl/log/check.h>
  #include <absl/log/log.h>
#endif

#include <algorithm>
#include <any>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <expected>
#include <filesystem>
#include <format>
#include <functional>
#include <initializer_list>
#include <map>
#include <mdspan>
#include <memory>
#include <numbers>
#include <numeric>
#include <optional>
#include <print>
#include <random>
#include <ranges>
#include <set>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace chr = std::chrono;
namespace fs = std::filesystem;
namespace fs = std::filesystem;
namespace num = std::numbers;
namespace ra = std::ranges;
namespace this_thread = std::this_thread;
namespace vi = std::ranges::views;

#ifndef MEADOW_NO_USING_STD
using std::any;
using std::array;
using std::byte;
using std::clamp;
using std::cmp_equal;
using std::cmp_greater;
using std::cmp_greater_equal;
using std::cmp_less;
using std::cmp_less_equal;
using std::cmp_not_equal;
using std::default_random_engine;
using std::deque;
using std::expected;
using std::function;
using std::holds_alternative;
using std::initializer_list;
using std::make_shared;
using std::make_unique;
using std::mdspan;
using std::monostate;
using std::nullopt;
using std::optional;
using std::pair;
using std::shared_ptr;
using std::span;
using std::string;
using std::string_view;
using std::to_underlying;
using std::tuple;
using std::unexpected;
using std::uniform_int_distribution;
using std::uniform_real_distribution;
using std::unique_ptr;
using std::unordered_map;
using std::unordered_set;
using std::variant;
using std::vector;
using std::weak_ptr;

  #if MEADOW_HAS_STD_FORMAT_AND_PRINT
using std::format;
using std::print;
using std::println;
  #else
using compat::format;
using compat::print;
using compat::println;
  #endif

// Without these, glibc's global C functions (double only) would be called for float arguments.
using std::abs;
using std::ceil;
using std::cos;
using std::exp;
using std::floor;
using std::log;
using std::log10;
using std::log2;
using std::pow;
using std::round;
using std::sin;
using std::sqrt;
#endif

#define BEGIN_END(X) std::begin(X), std::end(X)
#define MOVE(X) std::move(X)

inline void meadow_inline_void_function_with_empty_body() {}

#define NOP meadow_inline_void_function_with_empty_body()

#define UNUSED [[maybe_unused]]
#define NODIS [[nodiscard]]

#define MEADOW_PP_CAT(a, b) MEADOW_PP_CAT_I(a, b)

#ifdef _MSC_VER
  #define MEADOW_PP_CAT_I(a, b) MEADOW_PP_CAT_II(~, a##b)
  #define MEADOW_PP_CAT_II(p, res) res
#else
  #define MEADOW_PP_CAT_I(a, b) a##b
#endif

#ifdef _MSC_VER
  #define MEADOW_PP_STRINGIZE(text) MEADOW_PP_STRINGIZE_A((text))
  #define MEADOW_PP_STRINGIZE_A(arg) MEADOW_PP_STRINGIZE_I arg
#else
  #define MEADOW_PP_STRINGIZE(text) MEADOW_PP_STRINGIZE_I(text)
#endif
#define MEADOW_PP_STRINGIZE_I(...) #__VA_ARGS__

#define HOLDS(VARIANT, ALTERNATIVE) std::holds_alternative<ALTERNATIVE>(VARIANT)

#if MEADOW_HAS_ABSL == 0
// Fallbacks for absl's CHECK and DCHECK. A failed check prints the condition and its location, then terminates.
// CHECK is active in all builds, DCHECK only without NDEBUG (it's compiled but not evaluated with NDEBUG).
//
// Like absl's, they can be followed by `<< message`, but here the message is ignored. As in absl, it's evaluated only
// when the check fails.
[[noreturn]] void meadow_check_failed_handler(
  const char* condition, const std::source_location location = std::source_location::current()
);

namespace detail
{
// Created when a check fails. Like absl's LogMessageFatal, it terminates in its destructor, at the end of the
// statement, so `<< message` after the macro isn't unreachable code.
  #ifdef _MSC_VER
    #pragma warning(push)
    #pragma warning(disable: 4722) // Destructor never returns.
  #endif
class CheckFailed
{
public:
    explicit CheckFailed(
      const char* condition_arg, const std::source_location location_arg = std::source_location::current()
    )
        : condition(condition_arg)
        , location(location_arg)
    {
    }
    CheckFailed(const CheckFailed&) = delete;
    CheckFailed& operator=(const CheckFailed&) = delete;
    [[noreturn]] ~CheckFailed()
    {
        meadow_check_failed_handler(condition, location);
    }
    template<class T>
    CheckFailed& operator<<(const T&) noexcept
    {
        return *this;
    }

private:
    const char* condition;
    std::source_location location;
};
  #ifdef _MSC_VER
    #pragma warning(pop)
  #endif
} // namespace detail

  // `if (...) {} else ...` instead of `do {...} while (0)`, so `<< message` can follow. The `else` is already taken,
  // so `if (x) CHECK(y); else ...` still binds the user's `else` to the user's `if`.
  #define CHECK(COND) \
      if (COND) {     \
      } else          \
          ::detail::CheckFailed(#COND)
  #ifdef NDEBUG
    #define DCHECK(COND)      \
        if (true || (COND)) { \
        } else                \
            ::detail::CheckFailed(#COND)
  #else
    #define DCHECK(COND) CHECK(COND)
  #endif
#endif

// switch_variant from https://en.cppreference.com/w/cpp/utility/variant/visit
template<class... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};

template<class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

template<typename... Ts, typename Variant>
auto switch_variant(Variant&& variant, Ts&&... ts)
{
    return std::visit(overloaded{std::forward<Ts>(ts)...}, std::forward<Variant>(variant));
}

// Iterates over indices [0, size).
// Use it like this:
//     for(auto k: indices_of(vec)) { ...
auto indices_of(const auto& r)
{
    const auto s = std::ranges::size(r);
    constexpr decltype(s) zero{};
    return std::views::iota(zero, s);
}

// std::views::enumerate backport
#if !defined(__cpp_lib_ranges_enumerate)
namespace std::ranges::views
{
template<class R>
auto enumerate(R&& r)
{
    // Like std::views::enumerate, the index is range_difference_t and the result is sized if R is.
    using D = std::ranges::range_difference_t<R>;
    if constexpr (std::ranges::sized_range<R>) {
        return std::views::zip(std::views::iota(D{0}, static_cast<D>(std::ranges::size(r))), std::forward<R>(r));
    } else {
        return std::views::zip(std::views::iota(D{0}), std::forward<R>(r));
    }
}
} // namespace std::ranges::views
#endif

template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr R ifloor(T x)
{
    return detail::float_to_int_cast_core<R>(floor(x));
}

template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr R iround(T x)
{
    return detail::float_to_int_cast_core<R>(round(x));
}

template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr R iceil(T x)
{
    return detail::float_to_int_cast_core<R>(ceil(x));
}

namespace detail
{
template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr std::optional<R> try_float_to_int_cast_core(T fx)
{
    if (is_float_in_int_range<R>(fx)) {
        return static_cast<R>(fx);
    } else {
        return std::nullopt;
    }
}
} // namespace detail

template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr std::optional<R> try_ifloor(T x)
{
    return detail::try_float_to_int_cast_core<R>(floor(x));
}

template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr std::optional<R> try_iround(T x)
{
    return detail::try_float_to_int_cast_core<R>(round(x));
}

template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr std::optional<R> try_iceil(T x)
{
    return detail::try_float_to_int_cast_core<R>(ceil(x));
}

template<class To, class From>
    requires std::integral<To> && std::integral<From>
constexpr To iicast(From f)
{
    assert(std::in_range<To>(f));
    return static_cast<To>(f);
}

template<class To, class From>
    requires std::floating_point<To> && std::floating_point<From>
constexpr To ffcast(From f)
{
    return static_cast<To>(f);
}

template<class To, class From>
    requires std::floating_point<To> && std::integral<From>
constexpr To ifcast(From f)
{
    return static_cast<To>(f);
}

template<class From>
    requires std::integral<From> && std::unsigned_integral<From>
constexpr auto uscast(From f)
{
    using To = typename std::make_signed<From>::type;
    assert(std::in_range<To>(f));
    return static_cast<To>(f);
}

template<class From>
    requires std::integral<From> && std::signed_integral<From>
constexpr auto sucast(From f)
{
    using To = typename std::make_unsigned<From>::type;
    assert(std::in_range<To>(f));
    return static_cast<To>(f);
}

template<class From>
    requires std::integral<From>
constexpr auto scast(From f)
{
    using To = typename std::make_signed<From>::type;
    assert(std::in_range<To>(f));
    return static_cast<To>(f);
}

template<class From>
    requires std::integral<From>
constexpr auto ucast(From f)
{
    using To = typename std::make_unsigned<From>::type;
    assert(std::in_range<To>(f));
    return static_cast<To>(f);
}

template<class X, class Y>
NODIS double div_dbl(X x, Y y)
{
    return static_cast<double>(x) / static_cast<double>(y);
}

template<class X, class Y>
NODIS float div_flt(X x, Y y)
{
    return static_cast<float>(x) / static_cast<float>(y);
}

template<class X, class Y>
NODIS double mul_dbl(X x, Y y)
{
    return static_cast<double>(x) * static_cast<double>(y);
}

template<class X, class Y>
NODIS float mul_flt(X x, Y y)
{
    return static_cast<float>(x) * static_cast<float>(y);
}

#if MEADOW_HAS_ABSL == 1
template<class R>
NODIS R TRY_OR_FAIL(std::expected<R, std::string> X)
{
    LOG_IF(FATAL, !X) << X.error();
    return MOVE(*X);
}

template<>
inline void TRY_OR_FAIL(std::expected<void, std::string> X)
{
    LOG_IF(FATAL, !X) << X.error();
}
#endif

template<class R>
NODIS R TRY_OR_RUNTIME_ERROR(std::expected<R, std::string> X)
{
    if (X) {
        return MOVE(*X);
    }
    throw std::runtime_error(X.error());
}

template<>
inline void TRY_OR_RUNTIME_ERROR(std::expected<void, std::string> X)
{
    if (!X) {
        throw std::runtime_error(X.error());
    }
}

#define TRY_OR_RETURN_UNEXPECTED(EXPECTED)                                   \
    do {                                                                     \
        if (auto&& meadow_result = (EXPECTED); !meadow_result.has_value()) { \
            static_assert(                                                   \
              std::is_rvalue_reference_v<decltype(meadow_result)>,           \
              "EXPECTED should be a prvalue, like a function call"           \
            );                                                               \
            return std::unexpected(std::move(meadow_result.error()));        \
        }                                                                    \
    } while (0)

#define _MEADOW_TRY_ASSIGN_OR_RETURN_UNEXPECTED_CORE(LHS, EXPECTED, TMP_VAR)                              \
    auto&& TMP_VAR = (EXPECTED);                                                                          \
    static_assert(                                                                                        \
      std::is_rvalue_reference_v<decltype(TMP_VAR)>, "EXPECTED should be a prvalue, like a function call" \
    );                                                                                                    \
    if (!TMP_VAR.has_value()) {                                                                           \
        return std::unexpected(std::move(TMP_VAR.error()));                                               \
    }                                                                                                     \
    LHS = std::move(*TMP_VAR)

// Executes the `EXPECTED` expression which returns an expected rvalue. On error, `return unexpected(result.error())`
// Otherwise `LHS = std::move(*result)`
// LHS can be an lvalue or the left-hand side of an assignment expression (e.g. auto var, auto&& var, const auto& var,
// ...) Note: don't use this macro as a single statement: WRONG: `if (cond) TRY_ASSIGN_OR_RETURN_UNEXPECTED_ERROR(...);`
#define TRY_ASSIGN_OR_RETURN_UNEXPECTED(LHS, EXPECTED) \
    _MEADOW_TRY_ASSIGN_OR_RETURN_UNEXPECTED_CORE(LHS, EXPECTED, MEADOW_PP_CAT(__tmp_var__, __COUNTER__))

// Hash

template<class T>
std::size_t hash_value(const T& v)
{
    return std::hash<std::decay_t<T>>{}(v);
}

template<class T>
void hash_combine(std::size_t& seed, const T& v)
{
    seed ^= hash_value(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
}

template<class It>
std::size_t hash_range(It first, It last)
{
    std::size_t seed = 0;
    for (; first != last; ++first) {
        hash_combine(seed, *first);
    }
    return seed;
}

template<class It>
void hash_range(std::size_t& seed, It first, It last)
{
    for (; first != last; ++first) {
        hash_combine(seed, *first);
    }
}

namespace std
{
template<class A, class B>
struct hash<std::pair<A, B>> {
    std::size_t operator()(std::pair<A, B> const& s) const noexcept
    {
        auto h = ::hash_value(s.first);
        ::hash_combine(h, s.second);
        return h;
    }
};
} // namespace std

template<class T>
void remove_prefix(std::span<T>& s, size_t n)
{
    assert(n <= s.size());
    s = span(s.begin() + uscast(n), s.end());
}

template<class T>
void remove_postfix(std::span<T>& s, size_t n)
{
    assert(n <= s.size());
    s = span(s.begin(), s.end() - uscast(n));
}

template<class T>
std::span<T> without_prefix(std::span<T> s, size_t n)
{
    remove_prefix(s, n);
    return s;
}

template<class T>
std::span<T> without_postfix(std::span<T> s, size_t n)
{
    remove_postfix(s, n);
    return s;
}

template<class R, class B, class E>
    requires std::integral<R> && std::integral<B> && std::integral<E>
auto vi_iota(B b, E e)
{
    return vi::iota(iicast<R>(b), iicast<R>(e));
}

template<class T>
auto to_void_ptr(T* p)
{
    if constexpr (std::is_const_v<T>) {
        return static_cast<const void*>(p);
    } else {
        return static_cast<void*>(p);
    }
}

namespace detail
{
// Compute x - y, assert when the result is not representable in an int64_t.
inline int64_t signed_subtract_core(int64_t x, int64_t y)
{
    assert(!(y > 0 && x < INT64_MIN + y));
    assert(!(y < 0 && x > INT64_MAX + y));
    return x - y;
}
} // namespace detail

// Accept any combination of integral types (signed/unsigned) and compute the appropriate result type.
// assert for UB.
template<class X, class Y>
    requires std::integral<X> && std::integral<Y>
auto signed_subtract(X x, Y y)
{
    if constexpr (sizeof(X) == 1 && sizeof(Y) == 1) {
        return static_cast<int16_t>(x) - static_cast<int16_t>(y);
    } else if constexpr (sizeof(X) <= 2 && sizeof(Y) <= 2) {
        return static_cast<int32_t>(x) - static_cast<int32_t>(y);
    } else if constexpr (sizeof(X) <= 4 && sizeof(Y) <= 4) {
        return static_cast<int64_t>(x) - static_cast<int64_t>(y);
    } else {
        return detail::signed_subtract_core(iicast<int64_t>(x), iicast<int64_t>(y));
    }
}

// Returns errno (or the fopen_s error, which is also an errno value) on failure.
NODIS expected<FILE*, int> try_fopen(const char* filename, const char* mode);
