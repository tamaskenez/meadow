#pragma once

#include <meadow/cppext.h>

namespace iosr::statistics
{
// Hyndman & Fan quantile calculation method
// See: https://en.wikipedia.org/w/index.php?title=Quantile, chapter "Estimating quantiles from a sample"
// Also https://www.researchgate.net/publication/222105754_Sample_Quantiles_in_Statistical_Packages
enum class HyndmanFanMethodType {
    R4,
    R7,
    R8
};

// Compute weighted quantiles.
//
// Parameters:
//
//     0 <= p[] <= 1
//     if weights.size() == 0, unweighted quantiles will be computed, otherwise weights.size() must be equal to x.size()
//
// Reference implementation: https://github.com/IoSR-Surrey/MatlabToolbox/blob/master/%2Biosr/%2Bstatistics/quantile.m
vector<float> quantile(
  span<const float> x,
  span<const float> p, // Cumulative probability values.
  HyndmanFanMethodType method = HyndmanFanMethodType::R8,
  span<const float> weights = {} // Weight the values in x when calculating quantiles.
);

namespace detail
{
// The method-specific parts of `quantile`, for N >= 2 samples.
struct HyndmanFanMethod {
    bool (*min_con)(double N, double p); // Result is the smallest sample.
    bool (*max_con)(double N, double p); // Result is the largest sample.
    double (*h)(double N, double p);     // Otherwise: 1-based (unweighted) index into the sorted samples.
};
HyndmanFanMethod hyndman_fan_method(HyndmanFanMethodType method);
} // namespace detail
} // namespace iosr::statistics
