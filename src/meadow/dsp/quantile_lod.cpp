#include "quantile_lod.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <thread>

namespace
{
// Window of `W` samples, weighted by `weights` unless it's empty.
vector<float> compute_quantile_lod_reference_impl(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  size_t W,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method
)
{
    CHECK(0 <= lod_level && lod_level < 63);
    CHECK(0 < W);
    CHECK(weights.empty() || weights.size() == W);

    const auto S = samples.size();
    const auto Q = quantiles.size();
    const size_t step = size_t(1) << lod_level;
    const size_t R = (S + step - 1) / step;

    // For an even W the extra sample is on the right.
    const auto left = ptrdiff_t((W - 1) / 2);

    vector<float> result(Q * R);
    vector<float> window(W);
    for (size_t i = 0; i < R; ++i) {
        const auto first = ptrdiff_t(i * step) - left;
        for (size_t k = 0; k < W; ++k) {
            const auto ix = first + ptrdiff_t(k);
            // Samples outside of the input are zeros (silence), like in next_waveform_lod.m.
            window[k] = 0 <= ix && size_t(ix) < S ? samples[size_t(ix)] : 0.0f;
        }
        const auto q = iosr::statistics::quantile(window, quantiles, method, weights);
        std::ranges::copy(q, result.begin() + ptrdiff_t(i * Q));
    }
    return result;
}
} // namespace

vector<float> compute_quantile_lod_reference(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method
)
{
    CHECK(!weights.empty());
    return compute_quantile_lod_reference_impl(samples, lod_level, quantiles, weights.size(), weights, method);
}

namespace
{
struct Item {
    float value;
    uint32_t pos;
};

bool item_less(const Item& a, const Item& b)
{
    return a.value < b.value || (a.value == b.value && a.pos < b.pos);
}

// Maps floats to unsigned ints with the same order (for non-NaN values, -0 < +0).
uint32_t radix_key(float f)
{
    const auto u = std::bit_cast<uint32_t>(f);
    return u ^ (uint32_t(int32_t(u) >> 31) | 0x80000000u);
}

// Sorts `items` by (value, pos). The items must be in increasing order of pos, must not contain NaNs or -0 values.
// `tmp` is a work buffer of the same size.
void sort_items(Item* items, Item* tmp, size_t n)
{
    if (n < 64) {
        std::sort(items, items + n, item_less);
        return;
    }
    // LSD radix sort, 4 passes of 8 bits. It's stable, so equal values remain in increasing order of pos.
    uint32_t hist[4][256] = {};
    for (size_t k = 0; k < n; ++k) {
        const auto key = radix_key(items[k].value);
        for (int b = 0; b < 4; ++b) {
            ++hist[b][(key >> (8 * b)) & 0xff];
        }
    }
    Item* from = items;
    Item* to = tmp;
    for (int b = 0; b < 4; ++b) {
        auto& h = hist[b];
        if (h[(radix_key(items[0].value) >> (8 * b)) & 0xff] == n) {
            continue; // All keys have the same digit.
        }
        uint32_t offset = 0;
        for (auto& c : h) {
            const auto count = c;
            c = offset;
            offset += count;
        }
        for (size_t k = 0; k < n; ++k) {
            const auto digit = (radix_key(from[k].value) >> (8 * b)) & 0xff;
            to[h[digit]++] = from[k];
        }
        std::swap(from, to);
    }
    if (from != items) {
        std::memcpy(items, from, n * sizeof(Item));
    }
}
} // namespace

vector<float> compute_quantile_lod_reference(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  size_t unweighted_length,
  iosr::statistics::HyndmanFanMethodType method
)
{
    return compute_quantile_lod_reference_impl(samples, lod_level, quantiles, unweighted_length, {}, method);
}

vector<float> compute_quantile_lod_optimized(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method
)
{
    CHECK(0 <= lod_level && lod_level < 63);
    const size_t step = size_t(1) << lod_level;
    const size_t R = (samples.size() + step - 1) / step;
    return compute_quantile_lod_optimized(samples, lod_level, quantiles, weights, method, 0, R);
}

// Sliding window, see the description of the algorithm below.
vector<float> compute_quantile_lod_optimized(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method,
  size_t i_begin,
  size_t i_end,
  size_t max_threads
)
{
    // The windows are kept sorted in a work buffer, as (value, position) pairs. For each window:
    //
    // - The samples which the new window covers but the previous one didn't are copied to the end of the destination
    //   buffer and sorted.
    // - They are merged with the samples of the previous window (source buffer) which are still in the new window.
    //   The result is written to the beginning of the destination buffer. Since exactly the new samples are missing
    //   from the filtered previous window, the merge never overwrites unread new samples.
    // - The quantiles are computed from the sorted window, in a single pass.
    // - The source and destination buffers are swapped.
    //
    // The windows are processed in chunks in parallel, each chunk starts with sorting its first window completely.
    //
    // Positions are in padded coordinates: padded position `p` is samples[p - left] where samples outside of the input
    // are zeros. Window i covers [i * step, i * step + W).
    //
    // The result is the same as the reference's (up to floating point rounding), as long as the samples contain no
    // NaNs. The sort is by (value, position), which is the same order as the reference's stable sort.

    using iosr::statistics::detail::hyndman_fan_method;

    CHECK(0 <= lod_level && lod_level < 63);
    CHECK(!weights.empty());

    const auto S = samples.size();
    const auto Q = quantiles.size();
    const auto W = weights.size();
    const size_t step = size_t(1) << lod_level;
    const size_t R = (S + step - 1) / step;
    const size_t left = (W - 1) / 2;

    CHECK(i_begin <= i_end && i_end <= R);
    vector<float> result(Q * (i_end - i_begin));
    if (i_begin == i_end) {
        return result;
    }

    CHECK((i_end - 1) * step + W <= std::numeric_limits<uint32_t>::max());

    const auto padded_sample = [&](size_t p) -> float {
        // + 0.0f turns -0 into +0 for the radix sort.
        return p >= left && p - left < S ? samples[p - left] + 0.0f : 0.0f;
    };

    // Per-quantile setup. The window always has N = W samples (padding included), so everything depending only on N
    // and p is the same for every window.
    const auto mf = hyndman_fan_method(method);
    const double N = double(W);
    enum class Kind {
        min,
        max,
        interior
    };
    vector<Kind> kinds(Q);
    vector<double> huws(Q);
    vector<size_t> interior; // Indices of the interior quantiles, sorted by huw.
    for (size_t m = 0; m < Q; ++m) {
        CHECK(0 <= quantiles[m] && quantiles[m] <= 1);
        const double p = quantiles[m];
        if (W == 1 || mf.min_con(N, p)) {
            // For W == 1 every quantile is the single sample.
            kinds[m] = Kind::min;
        } else if (mf.max_con(N, p)) {
            kinds[m] = Kind::max;
        } else {
            kinds[m] = Kind::interior;
            huws[m] = mf.h(N, p);
            interior.push_back(m);
        }
    }
    std::ranges::stable_sort(interior, [&](size_t a, size_t b) {
        return huws[a] < huws[b];
    });

    // The reference normalizes the cumulative weights to sum to N.
    double weight_sum = 0;
    for (auto w : weights) {
        weight_sum += w;
    }
    CHECK(weight_sum > 0);
    const double factor = N / weight_sum;
    // 1 / (cumweights[k] - cumweights[k - 1]) by the window position of item k, to avoid divisions in the inner loop.
    // Zero weights are never used: a crossing can't happen at an item which doesn't increase the cumulative weight.
    vector<double> inv_scaled_weights(W);
    for (size_t j = 0; j < W; ++j) {
        inv_scaled_weights[j] = 1 / (weights[j] * factor);
    }

    // Interpolation in the sorted window at the 1-based index `h`, like `Qp` in the reference.
    const auto interpolate = [&](const Item* xs, double h) -> float {
        const double fh = std::floor(h);
        const auto k = std::clamp(size_t(fh), size_t(1), W) - 1;
        const double lo = xs[k].value;
        const double hi = xs[std::min(k + 1, W - 1)].value;
        return float(lo + (h - fh) * (hi - lo));
    };

    // Computes windows [chunk_begin, chunk_end).
    const auto process_chunk = [&](size_t chunk_begin, size_t chunk_end) {
        vector<Item> buffer_a(W), buffer_b(W), sort_tmp(W);
        Item* src = buffer_a.data();
        Item* dst = buffer_b.data();
        for (size_t i = chunk_begin; i < chunk_end; ++i) {
            const size_t start = i * step;

            // Build the sorted window into `dst`.
            const size_t n_new = i == chunk_begin ? W : std::min(step, W);
            const size_t n_kept = W - n_new;
            Item* const new_items = dst + n_kept;
            for (size_t k = 0; k < n_new; ++k) {
                const size_t p = start + W - n_new + k;
                new_items[k] = {padded_sample(p), uint32_t(p)};
            }
            sort_items(new_items, sort_tmp.data(), n_new);
            if (n_kept > 0) {
                // Remove the items which left the window from `src`, in place, keeping the order. Exactly n_kept
                // remain.
                size_t c = 0;
                for (size_t k = 0; k < W; ++k) {
                    const Item item = src[k];
                    src[c] = item;
                    c += item.pos >= start;
                }
                assert(c == n_kept);
                // Merge them with the new items into `dst`. Kept items have smaller positions than the new ones, so on
                // equal values they come first. The output never overtakes the unread new items: out - dst == (a - src)
                // + (b - new_items) <= b - dst.
                const Item* a = src;
                const Item* const a_end = src + n_kept;
                const Item* b = new_items;
                const Item* const b_end = new_items + n_new;
                Item* out = dst;
                while (a != a_end && b != b_end) {
                    const Item x = *a;
                    const Item y = *b;
                    const bool take_a = x.value <= y.value;
                    *out++ = take_a ? x : y;
                    a += take_a;
                    b += !take_a;
                }
                // If the new items run out first, copy the rest of the kept ones. Otherwise the remaining new items are
                // already in place.
                std::copy(a, a_end, out);
            }

            // Quantiles.
            float* const q = result.data() + (i - i_begin) * Q;
            const Item* const xs = dst;
            for (size_t m = 0; m < Q; ++m) {
                if (kinds[m] == Kind::min) {
                    q[m] = xs[0].value;
                } else if (kinds[m] == Kind::max) {
                    q[m] = xs[W - 1].value;
                }
            }
            // Single pass over the cumulative weights, resolving the interior quantiles in increasing order of huw.
            // Same as `weighted_index` + `Qp` in `quantile`: find the first k with cumweights[k] >= huw.
            size_t next = 0;
            double run = 0;
            double cw_prev = 0;
            for (size_t k = 0; k < W && next < interior.size(); ++k) {
                const size_t j = xs[k].pos - start;
                run += weights[j];
                const double cw = run * factor;
                for (; next < interior.size() && huws[interior[next]] <= cw; ++next) {
                    const auto m = interior[next];
                    const double huw = huws[m];
                    if (k == 0) {
                        // Not preceded by a cumulative weight: the reference uses the unweighted index.
                        q[m] = interpolate(xs, huw);
                    } else if (cw == huw) {
                        q[m] = xs[k].value;
                    } else {
                        // The weighted index is k + frac (1-based), so interpolate between xs[k - 1] and xs[k].
                        const double frac = (huw - cw_prev) * inv_scaled_weights[j];
                        const double lo = xs[k - 1].value;
                        q[m] = float(lo + frac * (double(xs[k].value) - lo));
                    }
                }
                cw_prev = cw;
            }
            // Not reached by the cumulative weights (only possible through rounding).
            for (; next < interior.size(); ++next) {
                const auto m = interior[next];
                q[m] = interpolate(xs, huws[m]);
            }

            std::swap(src, dst);
        }
    };

    // Each chunk's first window costs a full sort, so chunks shouldn't be too small. There are more chunks than threads
    // for load balancing (e.g. between performance and efficiency cores).
    const size_t hardware_threads = std::max(1u, std::thread::hardware_concurrency());
    const size_t n_threads = max_threads == 0 ? hardware_threads : std::min(max_threads, hardware_threads);
    const size_t n_windows = i_end - i_begin;
    const size_t total_work = n_windows * W;
    if (n_threads == 1 || total_work < 250'000) {
        process_chunk(i_begin, i_end);
        return result;
    }
    const size_t n_chunks = std::min(n_windows, 8 * n_threads);
    const size_t chunk_size = (n_windows + n_chunks - 1) / n_chunks;
    std::atomic<size_t> next_chunk = 0;
    vector<std::thread> threads;
    threads.reserve(n_threads);
    for (size_t t = 0; t < n_threads; ++t) {
        threads.emplace_back([&] {
            for (;;) {
                const size_t chunk_begin = i_begin + next_chunk.fetch_add(1) * chunk_size;
                if (chunk_begin >= i_end) {
                    return;
                }
                process_chunk(chunk_begin, std::min(chunk_begin + chunk_size, i_end));
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    return result;
}

namespace
{
// SplitMix64 finalizer, a fast, well mixing integer hash.
uint64_t hash64(uint64_t x)
{
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return x ^ (x >> 31);
}

// Floor division for a positive divisor.
ptrdiff_t floor_div(ptrdiff_t a, ptrdiff_t b)
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}
} // namespace

vector<float> compute_quantile_lod_decimated(
  span<const float> samples,
  int lod_level,
  span<const float> quantiles,
  span<const float> weights,
  iosr::statistics::HyndmanFanMethodType method,
  int decimation_level
)
{
    CHECK(0 <= decimation_level && decimation_level <= lod_level);
    CHECK(!weights.empty());
    if (decimation_level == 0) {
        return compute_quantile_lod_optimized(samples, lod_level, quantiles, weights, method);
    }

    const auto S = samples.size();
    const size_t d = size_t(1) << decimation_level;

    // Pick one sample from each block of d samples (the last block may be shorter).
    const size_t n_blocks = (S + d - 1) / d;
    vector<float> decimated(n_blocks);
    for (size_t b = 0; b < n_blocks; ++b) {
        const size_t first = b * d;
        const size_t length = std::min(d, S - first);
        const auto h = hash64(b);
        const size_t r = length == d ? (h & (d - 1)) : h % length;
        decimated[b] = samples[first + r];
    }

    // Map the weights to the blocks. Original window position k is at offset t = k - left from the center, and the
    // center is the first sample of its block, so offset t is in the block at block offset floor(t / d).
    const auto W = weights.size();
    const auto left = ptrdiff_t((W - 1) / 2);
    const ptrdiff_t o_min = floor_div(-left, ptrdiff_t(d));
    const ptrdiff_t o_max = floor_div(ptrdiff_t(W) - 1 - left, ptrdiff_t(d));
    // The decimated window must be centered the same way, i.e. its left part is (W' - 1) / 2 blocks. Make it odd and
    // symmetric, with zero weights for blocks outside of the original window.
    const ptrdiff_t decimated_left = std::max(-o_min, o_max);
    vector<float> decimated_weights(size_t(2 * decimated_left + 1));
    for (size_t k = 0; k < W; ++k) {
        const ptrdiff_t o = floor_div(ptrdiff_t(k) - left, ptrdiff_t(d));
        decimated_weights[size_t(o + decimated_left)] += weights[k];
    }
    for (auto& w : decimated_weights) {
        w /= float(d);
    }

    return compute_quantile_lod_optimized(
      decimated, lod_level - decimation_level, quantiles, decimated_weights, method
    );
}
