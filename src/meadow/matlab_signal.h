#pragma once

#include <cassert>
#include <cmath>
#include <complex>
#include <concepts>
#include <cstddef>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace matlab
{

template<class T>
    requires std::floating_point<T>
T mag2db(T x)
{
    assert(x >= 0);
    return x <= 0 ? static_cast<T>(-INFINITY) : static_cast<T>(20) * log10(x);
}

template<class T>
    requires std::floating_point<T>
T pow2db(T x)
{
    assert(x >= 0);
    return x <= 0 ? static_cast<T>(-INFINITY) : static_cast<T>(10) * log10(x);
}

template<class T>
    requires std::floating_point<T>
T db2mag(T x)
{
    return pow(static_cast<T>(10), x / 20);
}

template<class T>
    requires std::floating_point<T>
T db2pow(T x)
{
    return pow(static_cast<T>(10), x / 10);
}

double rectwin_fn(int n, int L);
double blackman_fn(int n, int L);
double gausswin_fn(int n, int L, double alpha);
double hann_poisson_fn(int n, int L, double alpha);
#if MEADOW_HAS_CYL_BESSEL_I == 1 || MEADOW_HAS_BOOST == 1
double kaiser_fn(int n, int L, double beta);
#endif

std::vector<double> blackman(int L);
std::vector<double> gausswin(int L, double alpha);
std::vector<double> hann_poisson(int L, double alpha);
#if MEADOW_HAS_CYL_BESSEL_I == 1 || MEADOW_HAS_BOOST == 1
std::vector<double> kaiser(int L, double beta);
#endif

double sinc(double x);

namespace FilterType
{
struct LowPass {
    double cutoff;
};
struct HighPass {
    double cutoff;
};
struct BandPass {
    double low_cutoff, high_cutoff;
};
struct BandStop {
    double low_cutoff, high_cutoff;
};
using V = std::variant<LowPass, HighPass, BandPass, BandStop>;
} // namespace FilterType

struct TransferFunctionCoeffs {
    std::vector<double> b, a; // Direct-form IIR coefficients, a[0] = 1.

    template<std::size_t N>
    std::span<const double, N> b_as_static_span() const
    {
        assert(b.size() == N);
        return std::span<const double, N>(b.data(), b.size());
    }
    template<std::size_t N>
    std::span<const double, N> a_as_static_span() const
    {
        assert(a.size() == N);
        return std::span<const double, N>(a.data(), a.size());
    }
};

// Returns direct-form IIR coefficients [b, a] of a digital Butterworth filter.
// Frequencies are normalized: 0 < Wn < 1, where 1 = Nyquist frequency.
// LP and HP produce a filter of the given order.
// BP and BS apply the LP-to-BP/BS transformation, producing a filter of order 2*order.
TransferFunctionCoeffs butter(int order, const FilterType::V& filter);

// Return the frequency response of the specified digital filter at the normalized frequency `w`.
// NOTE: following MATLAB conventions, `w` is in rad/s (positive frequencies: 0..pi),
// unlike other functions (e.g. `butter`) where the frequency is
// normalized to Nyquist (positive frequencies: 0..1)
std::complex<double> freqz(std::span<const double> b, std::span<const double> a, double w);

// Convert the analog filter `H(s) = b / a` to a discrete time system using the bilinear "Tustin" approximation with
// sample rate `fs` and optional frequency prewarping ('fp').
// Corresponds to one of the signatures of MATLAB's `bilinear` function.
TransferFunctionCoeffs
bilinear(std::span<const double> b, std::span<const double> a, double fs, std::optional<double> fp);

} // namespace matlab
