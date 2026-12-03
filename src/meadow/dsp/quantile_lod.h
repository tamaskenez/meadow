#pragma once

#include <meadow/iosr_statistics_quantile.h>

// Compute the quantiles of the downsampled sample value distribution around samples at regular intervals:
//
// With
//     S = samples.size();
//     W = weights.size() (or unweighted_length);
//     Q = quantiles.size();
//     step = 1 << lod_level;
//     R = ceil(S / step);
//     result represents a Q * R matrix, column major,
// the functions computes the weighted quantiles of the samples around samples[i * step] and assigns
// it to result[j] where i * Q <= j < (i + 1) * Q
//
// There are 2 implementations, the reference which is a straightforward implementation and the optimized. The optimized
// one gives the same results (up to floating point rounding), but requires that the samples contain no NaNs. It uses
// all hardware threads, unless limited by `max_threads`.
//
// Parameters:
//
//     0 <= lod_level
//     0 <= quantiles[] <= 1
//     0 <= weights[] <= 1
//     0 < weights.size(), it's recommended that it's odd.
//     0 < unweighted_length: the unweighted overload computes unweighted quantiles on a window of this many samples,
//                            it's recommended that it's odd.
//
// The window is defined by the weights: weights[k] belongs to samples[i * step - (W - 1) / 2 + k] (for an even W the
// extra sample is on the right). Samples outside of the input are treated as zeros.

vector<float> compute_quantile_lod_reference(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method
);
vector<float> compute_quantile_lod_reference(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  size_t unweighted_length,
  iosr::statistics::HyndmanFanMethodType method
);
vector<float> compute_quantile_lod_optimized(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method
);
// Computes only the windows [i_begin, i_end) (columns of the result matrix), i.e. the result is
// compute_quantile_lod_optimized(...)[i_begin * Q, i_end * Q). The windows still see the whole `samples`, so the result
// is exactly the same as the corresponding part of the whole computation, e.g. tiles can be computed independently.
//
//     0 <= i_begin <= i_end <= R
//     max_threads: the maximum number of threads to use, 0 means all hardware threads. With 1 everything runs on the
//                  calling thread. Small computations always run on the calling thread.
vector<float> compute_quantile_lod_optimized(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method,
  size_t i_begin,
  size_t i_end,
  size_t max_threads = 0
);

// Approximation of compute_quantile_lod_optimized for high LOD levels: it computes the quantiles on a stochastically
// decimated signal, which is (1 << decimation_level) times shorter, and so is the window.
//
// With d = 1 << decimation_level, the samples are divided into blocks of d samples, and one pseudo-random (but
// deterministic) sample is picked from each. The result is computed from these samples with
// compute_quantile_lod_optimized at lod_level - decimation_level, with the weights mapped to the blocks: a block's
// weight is the sum of its samples' weights divided by d. The result has the same size and layout as
// compute_quantile_lod_optimized's, the centers are the same up to the jitter of the pick (< d samples).
//
// The picks are pseudo-random rather than every d-th sample, so that periodic signals are not sampled at the same few
// phases.
//
// Parameters: same as compute_quantile_lod_optimized's, plus
//
//     0 <= decimation_level <= lod_level, decimation_level == 0 is the same as compute_quantile_lod_optimized.
vector<float> compute_quantile_lod_decimated(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method,
  int decimation_level
);
