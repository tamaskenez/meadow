#pragma once

#include <cassert>
#include <cmath>
#include <concepts>
#include <limits>

namespace detail
{
// True if the integer-valued fx is representable in R, so static_cast<R>(fx) is defined.
// The upper bound is the exclusive 2^digits (max() + 1): max() itself is usually not representable in T and
// static_cast<T>(max()) would round up to 2^digits, which is out of range. Both lowest() (0 or -2^digits) and
// 2^digits are powers of two, which are exact in T.
template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr bool is_float_in_int_range(T fx)
{
    constexpr T upper = static_cast<T>(std::numeric_limits<R>::max() / 2 + 1) * T(2);
    return !std::isnan(fx) && static_cast<T>(std::numeric_limits<R>::lowest()) <= fx && fx < upper;
}

template<class R, class T>
    requires std::integral<R> && std::floating_point<T>
constexpr R float_to_int_cast_core(T fx)
{
    assert(is_float_in_int_range<R>(fx));
    return static_cast<R>(fx);
}
} // namespace detail
