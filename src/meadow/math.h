#pragma once

#include "meadow/cppext.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
NODIS constexpr auto square(T x)
{
    return x * x;
}

// Fit a parabola (a * x^2 + b * x + c)
// through (-1, ym1), (0, y0), (1, yp1) and return the point where the derivative is zero.
//
// Precond: (ym1 + yp1) / 2 - y0 != 0 which means a != 0
//
// The function returns {x, f(x)} where df/dx = 0.
//
// For tiny `a` the solution will be unreliable, with a = 0 it will divide by zero and result will be {NAN, NAN} or
// {±INF, NAN}

NODIS std::pair<double, double> extremum_of_parabola(double ym1, double y0, double yp1);

#if MEADOW_HAS_EIGEN == 1
// Fit a parabola through xs, ys and return the point where the derivative is zero.
template<class R, class X, class Y>
std::pair<R, R> extremumOfParabola(std::span<const X> xs, std::span<const Y> ys);
#endif

template<class T>
    requires std::integral<T>
NODIS constexpr bool is_even(T x)
{
    return (x & 1) == 0;
}

template<class T>
    requires std::integral<T>
NODIS constexpr bool is_odd(T x)
{
    return (x & 1) == 1;
}

template<class T>
    requires std::floating_point<T>
NODIS T sgn(T x)
{
    switch (std::fpclassify(x)) {
    case FP_NAN:
    case FP_ZERO:
        return x;
    default:
        return std::signbit(x) ? T(-1) : T(1);
    }
}

template<class T>
    requires std::signed_integral<T>
NODIS T sgn(T x)
{
    return x > T(0) ? T(1) : x >> (sizeof(T) * 8 - 1);
}

template<class T>
    requires std::unsigned_integral<T>
NODIS T sgn(T x)
{
    return x > T(0) ? T(1) : T(0);
}

// Negative x will be correctly handled, resulting in "modulo" not remainder. Undefined behavior if y <= 0.
template<class T>
    requires std::floating_point<T>
NODIS T modulo(T x, T y)
{
    assert(y > 0);
    return std::fmod(std::fmod(x, y) + y, y);
}

namespace detail
{
// Mixed signedness is rejected because the usual arithmetic conversions would silently turn a negative operand into a
// huge unsigned value.
template<class X, class Y>
concept integrals_of_same_signedness =
  std::integral<X> && std::integral<Y> && (std::is_signed_v<X> == std::is_signed_v<Y>);
} // namespace detail

// Negative x will be correctly handled, resulting in "modulo" not remainder, in [0, y). Undefined behavior if y <= 0.
// The operands must have the same signedness.
template<class X, class Y>
    requires detail::integrals_of_same_signedness<X, Y>
NODIS constexpr auto modulo(X x, Y y) -> decltype(x % y)
{
    using T = decltype(x % y);
    assert(y > 0);
    const T r = T(x) % T(y);
    if constexpr (std::is_signed_v<T>) {
        if (r < 0) {
            return T(r + T(y)); // Can't overflow: r is in (-y, 0).
        }
    }
    return r;
}

namespace detail
{

// Returns the sign (-1, 0, 1) of 2 * |r| - |y| without overflow. Precond: |r| < |y|.
template<std::integral T>
constexpr int sign_of_twice_abs_remainder_minus_abs_divisor(T r, T y)
{
    if constexpr (std::is_signed_v<T>) {
        // Work with -|v| which, unlike |v|, is always representable.
        const T neg_abs_r = r < 0 ? r : T(-r);
        const T neg_abs_y = y < 0 ? y : T(-y);
        const T neg_rest = T(neg_abs_y - neg_abs_r); // -(|y| - |r|), in [neg_abs_y, 0]
        return neg_abs_r < neg_rest ? 1 : (neg_abs_r == neg_rest ? 0 : -1);
    } else {
        const T rest = T(y - r);
        return r > rest ? 1 : (r == rest ? 0 : -1);
    }
}

enum class HalfRounding {
    upwards,
    away_from_zero
};

template<HalfRounding k_half_rounding, std::integral T>
constexpr T divide_and_round_to_nearest(T x, T y)
{
    assert(y != 0);
    T q = x / y; // Truncated towards zero.
    const T r = x % y;
    if (r == 0) {
        return q;
    }
    bool negative_quotient = false;
    if constexpr (std::is_signed_v<T>) {
        negative_quotient = (r < 0) != (y < 0); // r has the sign of x.
    }
    const int c = sign_of_twice_abs_remainder_minus_abs_divisor(r, y);
    // Here |y| >= 2, so |q| is at most half of the type's range and the adjustment can't overflow.
    if (c > 0 || (c == 0 && (k_half_rounding == HalfRounding::away_from_zero || !negative_quotient))) {
        if (negative_quotient) {
            --q;
        } else {
            ++q;
        }
    }
    return q;
}
} // namespace detail

// Integer division, rounding towards negative infinity, even in the case of negative dividends.
// The operands must have the same signedness. Precond: y != 0 and the result is representable (like for `x / y`).
template<class X, class Y>
    requires detail::integrals_of_same_signedness<X, Y>
NODIS constexpr auto divide_and_floor(X x, Y y) -> decltype(x / y)
{
    using T = decltype(x / y);
    assert(y != 0);
    const T q = T(x) / T(y);
    if constexpr (std::is_signed_v<T>) {
        const T r = T(x) % T(y);
        if (r != 0 && ((r < 0) != (y < 0))) {
            return T(q - 1);
        }
    }
    return q;
}

// Integer division, rounding towards positive infinity, even in the case of negative dividends.
// The operands must have the same signedness. Precond: y != 0 and the result is representable (like for `x / y`).
template<class X, class Y>
    requires detail::integrals_of_same_signedness<X, Y>
NODIS constexpr auto divide_and_ceil(X x, Y y) -> decltype(x / y)
{
    using T = decltype(x / y);
    assert(y != 0);
    const T q = T(x) / T(y);
    const T r = T(x) % T(y);
    // The quotient is positive (or a positive fraction truncated to zero) if r and y have the same sign. With r != 0,
    // |y| >= 2, so q + 1 can't overflow.
    bool positive_quotient = r != 0;
    if constexpr (std::is_signed_v<T>) {
        positive_quotient = positive_quotient && ((r < 0) == (y < 0));
    }
    return positive_quotient ? T(q + 1) : q;
}

// Integer division, rounding to nearest, half is rounded towards positive infinity.
// The operands must have the same signedness. Precond: y != 0 and the result is representable (like for `x / y`).
template<class X, class Y>
    requires detail::integrals_of_same_signedness<X, Y>
NODIS constexpr auto divide_and_round_upwards(X x, Y y) -> decltype(x / y)
{
    using T = decltype(x / y);
    return detail::divide_and_round_to_nearest<detail::HalfRounding::upwards>(T(x), T(y));
}

// Integer division, rounding to nearest, half is rounded away from zero (like std::round).
// The operands must have the same signedness. Precond: y != 0 and the result is representable (like for `x / y`).
template<class X, class Y>
    requires detail::integrals_of_same_signedness<X, Y>
NODIS constexpr auto divide_and_round_away(X x, Y y) -> decltype(x / y)
{
    using T = decltype(x / y);
    return detail::divide_and_round_to_nearest<detail::HalfRounding::away_from_zero>(T(x), T(y));
}

namespace detail
{
// The integer types std::cmp_less accepts: not bool and not the character types.
template<class T>
concept cmp_integer =
  std::integral<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, char> && !std::is_same_v<T, wchar_t>
  && !std::is_same_v<T, char8_t> && !std::is_same_v<T, char16_t> && !std::is_same_v<T, char32_t>;

// a <= b and a < b, using std::cmp_less_equal and std::cmp_less for integers, so that mixed signedness compares the
// values.
template<class A, class B>
constexpr bool range_less_equal(const A& a, const B& b)
{
    if constexpr (cmp_integer<A> && cmp_integer<B>) {
        return std::cmp_less_equal(a, b);
    } else {
        return a <= b;
    }
}

template<class A, class B>
constexpr bool range_less(const A& a, const B& b)
{
    if constexpr (cmp_integer<A> && cmp_integer<B>) {
        return std::cmp_less(a, b);
    } else {
        return a < b;
    }
}
} // namespace detail

// lo <= x <= hi. Precond: lo <= hi. Integers of any signedness can be mixed.
template<class X, class L, class H>
NODIS constexpr bool in_cc_range(const X& x, const L& lo, const H& hi)
{
    if consteval {
        if (!detail::range_less_equal(lo, hi)) {
            throw std::invalid_argument("Invalid range: lo must be less than or equal to hi");
        }
    } else {
        assert(detail::range_less_equal(lo, hi));
    }
    return detail::range_less_equal(lo, x) && detail::range_less_equal(x, hi);
}

// lo <= x < hi. Precond: lo <= hi. Integers of any signedness can be mixed.
template<class X, class L, class H>
NODIS constexpr bool in_co_range(const X& x, const L& lo, const H& hi)
{
    assert(detail::range_less_equal(lo, hi));
    return detail::range_less_equal(lo, x) && detail::range_less(x, hi);
}

// lo < x < hi. Precond: lo <= hi (lo == hi is allowed but the result is always false). Integers of any signedness can
// be mixed.
template<class X, class L, class H>
NODIS constexpr bool in_oo_range(const X& x, const L& lo, const H& hi)
{
    assert(detail::range_less_equal(lo, hi));
    return detail::range_less(lo, x) && detail::range_less(x, hi);
}

template<class T>
    requires std::floating_point<T>
NODIS T minus_round(T x)
{
    return x - round(x);
}

template<class X>
    requires std::floating_point<X>
NODIS constexpr bool equal_epsilon(X x, X y, X eps)
{
    return in_cc_range(x - y, -eps, eps);
}

template<class X>
    requires std::floating_point<X>
NODIS constexpr bool equal_epsilon(span<const X> x, span<const X> y, X eps)
{
    if (x.size() != y.size()) {
        return false;
    }
    for (size_t i = 0; i < x.size(); ++i) {
        if (!equal_epsilon(x[i], y[i], eps)) {
            return false;
        }
    }
    return true;
}

// Round to specified decimal places after the decimal point (num_digits >= 0).
// If num_digits < 0, rounds to multiplies of pow(10, -num_digits).
template<class F>
    requires std::floating_point<F>
NODIS F round_to_digits(F x, int num_digits)
{
    const auto unit = pow(10.0, num_digits);
    return ffcast<F>(round(x * unit) / unit);
}

namespace detail
{
// The number of steps from begin to end, like in MATLAB's colon operator: (end - begin) / step is rounded to nearest,
// and decremented if the last element would overshoot `end` by more than a tolerance. So regspace(0.0, 0.1, 0.3)
// contains 0.3 although 0.3 / 0.1 < 3. Precond: step != 0, step points from begin towards end.
template<class T>
    requires std::floating_point<T>
size_t regspace_num_steps(T begin, T step, T end)
{
    const T tol = T(2) * std::numeric_limits<T>::epsilon() * std::max(std::abs(begin), std::abs(end));
    auto n = iround<size_t>((end - begin) / step);
    const T overshoot = (begin + ifcast<T>(n) * step - end) * (step < T(0) ? T(-1) : T(1));
    if (n > 0 && overshoot > tol) {
        --n;
    }
    return n;
}
} // namespace detail

// Like MATLAB's begin:step:end, the elements are begin + i * step, clamped to end.
template<class T>
    requires std::floating_point<T>
NODIS std::vector<T> regspace(T begin, T step, T end)
{
    std::vector<T> result;
    if (step < T(0)) {
        if (begin < end) {
            assert(false);
        } else {
            auto n = detail::regspace_num_steps(begin, step, end) + 1;
            result.reserve(n);
            for (size_t i = 0; i < n; ++i) {
                result.push_back(std::max(end, begin + ifcast<T>(i) * step));
            }
        }
    } else if (T(0) < step) {
        if (begin > end) {
            assert(false);
        } else {
            auto n = detail::regspace_num_steps(begin, step, end) + 1;
            result.reserve(n);
            for (size_t i = 0; i < n; ++i) {
                result.push_back(std::min(end, begin + ifcast<T>(i) * step));
            }
        }
    } else {
        assert(false);
    }
    return result;
}

template<class T>
    requires std::integral<T>
NODIS std::vector<T> regspace(T begin, T step, T end)
{
    std::vector<T> result;
    if (step < T(0)) {
        if (begin < end) {
            assert(false);
        } else {
            const auto n = iicast<size_t>((end - begin) / step) + 1;
            result.reserve(n);
            for (size_t i = 0; i < n; ++i) {
                result.push_back(begin + iicast<T>(i) * step);
            }
        }
    } else if (T(0) < step) {
        if (begin > end) {
            assert(false);
        } else {
            auto n = iicast<size_t>((end - begin) / step) + 1;
            result.reserve(n);
            for (size_t i = 0; i < n; ++i) {
                result.push_back(begin + iicast<T>(i) * step);
            }
        }
    } else {
        assert(false);
    }
    return result;
}

template<class T>
    requires std::floating_point<T>
NODIS pair<T, T> floor_frac(T x)
{
    const auto integral = floor(x);
    return pair(integral, x - integral);
}

template<class I, class T>
    requires std::floating_point<T>
NODIS pair<I, T> ifloor_frac(T x)
{
    const auto integral = floor(x);
    return pair(detail::float_to_int_cast_core<I>(integral), x - integral);
}

enum class VarianceNorm {
    sample,    // Normalize by count() - 1
    population // Normalize by count()
};

// Statistics of a continuously sampled process, updated incrementally, without storing the samples.
class RunningStat
{
public:
    // Adds a sample. Samples must be finite.
    void operator()(double sample);
    void reset();

    NODIS size_t count() const;

    // Precond: count() > 0. Return NaN if the precondition is not met.
    NODIS double mean() const;
    NODIS double min() const;
    NODIS double max() const;
    NODIS double range() const;
    // Precond: count() > 1 with VarianceNorm::sample, count() > 0 with VarianceNorm::population. Return NaN if the
    // precondition is not met.
    NODIS double var(VarianceNorm norm = VarianceNorm::sample) const;
    NODIS double stddev(VarianceNorm norm = VarianceNorm::sample) const;

private:
    size_t num_samples = 0;
    double running_mean = 0;
    double sum_sq_dev = 0; // Sum of the squared deviations from the running mean.
    double min_sample = INFINITY;
    double max_sample = -INFINITY;
};

// Quick linear interpolation, without the branches of std::lerp, which makes them suitable for hot, vectorizable
// loops. Both return a for t == 0 and extrapolate for t outside [0, 1]. Neither handles infinite arguments.
//
// qlerp_sym: (1 - t) * a + t * b
// - Exact at both ends: returns a for t == 0 and b for t == 1.
// - Not monotonic in t: the two terms are rounded separately, so the result can step backwards by an ulp or so.
// - Not exactly symmetric: qlerp_sym(a, b, t) and qlerp_sym(b, a, 1 - t) can differ by an ulp, e.g. because the
//   compiler may contract the expression into an FMA.
//
// qlerp_asym: a + t * (b - a)
// - Exact at t == 0, but for t == 1 it can be a few ulps away from b.
// - Monotonic in t (if b - a doesn't overflow).
NODIS constexpr float qlerp_sym(float a, float b, float t) noexcept
{
    return (1.0f - t) * a + t * b;
}
NODIS constexpr double qlerp_sym(double a, double b, double t) noexcept
{
    return (1.0 - t) * a + t * b;
}
NODIS constexpr float qlerp_asym(float a, float b, float t) noexcept
{
    return a + t * (b - a);
}
NODIS constexpr double qlerp_asym(double a, double b, double t) noexcept
{
    return a + t * (b - a);
}

// Quick midpoint: (a + b) / 2, without the range checks of std::midpoint, which makes it suitable for hot,
// vectorizable loops.
// - Correctly rounded and exactly symmetric, the same as std::midpoint for finite a, b with |a|, |b| <= max() / 2.
// - Unlike std::midpoint, it overflows to ±inf if a + b does, and may lose precision if a + b is subnormal.
// Floating point only: for integers (a + b) / 2 can overflow and rounds differently than std::midpoint.
template<class T>
    requires std::floating_point<T>
NODIS constexpr T qmidpoint(T a, T b) noexcept
{
    return (a + b) / 2;
}
