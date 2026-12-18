#pragma once

#include "meadow/cppext.h"

#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <limits>
#include <numeric>
#include <string_view>
#include <type_traits>
#include <utility>

// Rational number with int64_t numerator and denominator, based on boost::rational
// (https://www.boost.org/doc/libs/latest/boost/rational.hpp). Differences:
//
// - Fixed int64_t storage instead of a template parameter.
// - Overflow is checked in all builds (fails like CHECK) instead of being undefined behavior. The intermediate results
//   are kept small with boost's gcd tricks, but in rare cases an operation can still fail when the result would fit.
// - A zero denominator and division by zero fail like CHECK instead of throwing.
// - INT64_MIN is never a valid numerator or denominator, so negation and abs can't overflow. Integers converted to
//   Rational must be in [-INT64_MAX, INT64_MAX].
// - Comparison uses boost's continued fraction expansion (exact, can't overflow), exposed as operator<=>.
// - No increment/decrement operators, no stream input, no implicit conversion to bool or floating point.
//
// Invariant: always normalized, i.e. gcd(numerator, denominator) == 1 and denominator > 0 (0 is 0/1). So defaulted
// equality and hashing are correct.
//
// In constant evaluation a failed check is a compile error.

class Rational;

namespace detail
{
// Integral types usable with Rational: all except bool.
template<class T>
concept RationalInt = std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>;

[[noreturn]] void rational_check_failed(const char* message);
} // namespace detail

class Rational
{
public:
    using int_type = std::int64_t;

    constexpr Rational() = default;

    // Implicit, so `r + 1`, `r == 0` and `Rational r = 3;` work.
    template<detail::RationalInt I>
    constexpr Rational(I n) // NOLINT(google-explicit-constructor)
        : num(from_integral(n))
    {
    }

    template<detail::RationalInt N, detail::RationalInt D>
    constexpr Rational(N n, D d)
        : Rational(normalize(from_integral(n), from_integral(d)))
    {
    }

    NODIS constexpr int_type numerator() const
    {
        return num;
    }
    NODIS constexpr int_type denominator() const
    {
        return den;
    }

    NODIS constexpr double to_double() const
    {
        return static_cast<double>(num) / static_cast<double>(den);
    }

    // Unary operators.

    NODIS constexpr Rational operator+() const
    {
        return *this;
    }
    NODIS constexpr Rational operator-() const
    {
        return Rational(-num, den, normalized_tag{});
    }
    NODIS friend constexpr Rational abs(const Rational& x)
    {
        return Rational(x.num < 0 ? -x.num : x.num, x.den, normalized_tag{});
    }

    // Rational-Rational arithmetic.

    NODIS friend constexpr Rational operator+(const Rational& x, const Rational& y)
    {
        return add_fraction(x, y.num, y.den);
    }
    NODIS friend constexpr Rational operator-(const Rational& x, const Rational& y)
    {
        return add_fraction(x, -y.num, y.den);
    }
    NODIS friend constexpr Rational operator*(const Rational& x, const Rational& y)
    {
        // Cross-reduce first, the result is then already normalized.
        const int_type g1 = std::gcd(x.num, y.den);
        const int_type g2 = std::gcd(y.num, x.den);
        return Rational(checked_mul(x.num / g1, y.num / g2), checked_mul(x.den / g2, y.den / g1), normalized_tag{});
    }
    NODIS friend constexpr Rational operator/(const Rational& x, const Rational& y)
    {
        check(y.num != 0, "division by zero");
        const int_type g1 = std::gcd(x.num, y.num);
        const int_type g2 = std::gcd(x.den, y.den);
        return with_sign_fixed(checked_mul(x.num / g1, y.den / g2), checked_mul(x.den / g2, y.num / g1));
    }

    // Rational-integer arithmetic, without the gcd work a conversion to Rational would mean.

    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator+(const Rational& x, I i)
    {
        // gcd(num + i * den, den) == gcd(num, den) == 1.
        return Rational(checked_add(x.num, checked_mul(from_integral(i), x.den)), x.den, normalized_tag{});
    }
    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator+(I i, const Rational& x)
    {
        return x + i;
    }
    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator-(const Rational& x, I i)
    {
        return Rational(checked_add(x.num, -checked_mul(from_integral(i), x.den)), x.den, normalized_tag{});
    }
    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator-(I i, const Rational& x)
    {
        return Rational(checked_add(checked_mul(from_integral(i), x.den), -x.num), x.den, normalized_tag{});
    }
    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator*(const Rational& x, I i)
    {
        const int_type v = from_integral(i);
        const int_type g = std::gcd(v, x.den);
        return Rational(checked_mul(x.num, v / g), x.den / g, normalized_tag{});
    }
    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator*(I i, const Rational& x)
    {
        return x * i;
    }
    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator/(const Rational& x, I i)
    {
        const int_type v = from_integral(i);
        check(v != 0, "division by zero");
        const int_type g = std::gcd(x.num, v);
        return with_sign_fixed(x.num / g, checked_mul(x.den, v / g));
    }
    template<detail::RationalInt I>
    NODIS friend constexpr Rational operator/(I i, const Rational& x)
    {
        const int_type v = from_integral(i);
        check(x.num != 0, "division by zero");
        const int_type g = std::gcd(v, x.num);
        return with_sign_fixed(checked_mul(v / g, x.den), x.num / g);
    }

    // Compound assignment.

    constexpr Rational& operator+=(const Rational& y)
    {
        return *this = *this + y;
    }
    constexpr Rational& operator-=(const Rational& y)
    {
        return *this = *this - y;
    }
    constexpr Rational& operator*=(const Rational& y)
    {
        return *this = *this * y;
    }
    constexpr Rational& operator/=(const Rational& y)
    {
        return *this = *this / y;
    }
    template<detail::RationalInt I>
    constexpr Rational& operator+=(I i)
    {
        return *this = *this + i;
    }
    template<detail::RationalInt I>
    constexpr Rational& operator-=(I i)
    {
        return *this = *this - i;
    }
    template<detail::RationalInt I>
    constexpr Rational& operator*=(I i)
    {
        return *this = *this * i;
    }
    template<detail::RationalInt I>
    constexpr Rational& operator/=(I i)
    {
        return *this = *this / i;
    }

    // Comparison. Valid for integers of any value, also outside of Rational's range.

    NODIS friend constexpr bool operator==(const Rational&, const Rational&) = default;

    NODIS friend constexpr std::strong_ordering operator<=>(const Rational& x, const Rational& y)
    {
        if (x.den == y.den) {
            return x.num <=> y.num;
        }
        return compare(x.num, x.den, y.num, y.den);
    }

    template<detail::RationalInt I>
    NODIS friend constexpr bool operator==(const Rational& x, I i)
    {
        return x.den == 1 && std::cmp_equal(x.num, i);
    }

    template<detail::RationalInt I>
    NODIS friend constexpr std::strong_ordering operator<=>(const Rational& x, I i)
    {
        if (std::cmp_greater(i, max_int)) {
            return std::strong_ordering::less;
        }
        if (std::cmp_less(i, -max_int)) {
            return std::strong_ordering::greater;
        }
        const auto [q, r] = floor_div_mod(x.num, x.den);
        const auto v = static_cast<int_type>(i);
        if (q != v) {
            return q <=> v;
        }
        return r == 0 ? std::strong_ordering::equal : std::strong_ordering::greater;
    }

    template<class CharT, class Traits>
    friend std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os, const Rational& x)
    {
        os << x.num;
        if (x.den != 1) {
            os << '/' << x.den;
        }
        return os;
    }

private:
    static constexpr int_type max_int = std::numeric_limits<int_type>::max();

    struct normalized_tag {
    };

    int_type num = 0;
    int_type den = 1;

    constexpr Rational(int_type n, int_type d, normalized_tag)
        : num(n)
        , den(d)
    {
    }

    static constexpr void check(bool ok, const char* message)
    {
        if (!ok) [[unlikely]] {
            detail::rational_check_failed(message);
        }
    }

    template<detail::RationalInt I>
    NODIS static constexpr int_type from_integral(I i)
    {
        check(std::cmp_less_equal(i, max_int) && std::cmp_greater_equal(i, -max_int), "integer out of range");
        return static_cast<int_type>(i);
    }

    // Arguments and result in [-max_int, max_int].
    NODIS static constexpr int_type checked_add(int_type a, int_type b)
    {
        check(b >= 0 ? a <= max_int - b : a >= -max_int - b, "overflow");
        return a + b;
    }

    // Arguments and result in [-max_int, max_int].
    NODIS static constexpr int_type checked_mul(int_type a, int_type b)
    {
#if defined(__GNUC__) || defined(__clang__)
        int_type r{};
        check(!__builtin_mul_overflow(a, b, &r) && r != -max_int - 1, "overflow");
        return r;
#else
        // |a| * |b| <= max_int is exactly the condition, as the range is symmetric.
        if (a != 0 && b != 0) {
            check((a < 0 ? -a : a) <= max_int / (b < 0 ? -b : b), "overflow");
        }
        return a * b;
#endif
    }

    // d > 0. Returns {q, r} with n == q * d + r and 0 <= r < d.
    NODIS static constexpr std::pair<int_type, int_type> floor_div_mod(int_type n, int_type d)
    {
        int_type q = n / d;
        int_type r = n % d;
        if (r < 0) {
            --q;
            r += d;
        }
        return {q, r};
    }

    // n and d are coprime, d != 0.
    NODIS static constexpr Rational with_sign_fixed(int_type n, int_type d)
    {
        return d < 0 ? Rational(-n, -d, normalized_tag{}) : Rational(n, d, normalized_tag{});
    }

    NODIS static constexpr Rational normalize(int_type n, int_type d)
    {
        check(d != 0, "zero denominator");
        const int_type g = std::gcd(n, d);
        return with_sign_fixed(n / g, d / g);
    }

    // x + n / d, n / d normalized. boost's algorithm, the result is normalized without a full gcd reduction.
    NODIS static constexpr Rational add_fraction(const Rational& x, int_type n, int_type d)
    {
        const int_type g = std::gcd(x.den, d);
        const int_type xd_g = x.den / g;
        int_type rn = checked_add(checked_mul(x.num, d / g), checked_mul(n, xd_g));
        const int_type g2 = std::gcd(rn, g);
        rn /= g2;
        return Rational(rn, checked_mul(xd_g, d / g2), normalized_tag{});
    }

    // Compares n1 / d1 with n2 / d2 (d1, d2 > 0) by continued fraction expansion, like boost. Never overflows.
    NODIS static constexpr std::strong_ordering compare(int_type n1, int_type d1, int_type n2, int_type d2)
    {
        bool reversed = false;
        for (;;) {
            const auto [q1, r1] = floor_div_mod(n1, d1);
            const auto [q2, r2] = floor_div_mod(n2, d2);
            if (q1 != q2) {
                return reversed ? q2 <=> q1 : q1 <=> q2;
            }
            if (r1 == 0 || r2 == 0) {
                return reversed ? r2 <=> r1 : r1 <=> r2;
            }
            // Compare r1 / d1 with r2 / d2, both in (0, 1): same as comparing d2 / r2 with d1 / r1.
            n1 = d1;
            d1 = r1;
            n2 = d2;
            d2 = r2;
            reversed = !reversed;
        }
    }
};

template<>
struct std::hash<Rational> {
    std::size_t operator()(const Rational& x) const noexcept
    {
        auto h = ::hash_value(x.numerator());
        ::hash_combine(h, x.denominator());
        return h;
    }
};

// Formats as "3/8", or "3" if the denominator is 1. Accepts the format spec of strings, e.g. "{:>8}".
#if MEADOW_HAS_STD_FORMAT_AND_PRINT
template<>
struct std::formatter<Rational> : std::formatter<std::string_view> {
    auto format(const Rational& x, std::format_context& ctx) const
    {
        const auto s = x.denominator() == 1 ? std::format("{}", x.numerator())
                                            : std::format("{}/{}", x.numerator(), x.denominator());
        return std::formatter<std::string_view>::format(s, ctx);
    }
};
#else
template<>
struct fmt::formatter<Rational> : fmt::formatter<std::string_view> {
    auto format(const Rational& x, fmt::format_context& ctx) const
    {
        const auto s = x.denominator() == 1 ? fmt::format("{}", x.numerator())
                                            : fmt::format("{}/{}", x.numerator(), x.denominator());
        return fmt::formatter<std::string_view>::format(s, ctx);
    }
};
#endif
