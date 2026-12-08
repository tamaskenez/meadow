#include "quantile_lod.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <numbers>
#include <random>
#include <tuple>

using iosr::statistics::HyndmanFanMethodType;

TEST(quantile_lod, reference)
{
    const vector<float> samples = {1, 2, 3, 4, 5, 6, 7, 8};
    const vector<float> p = {0, 0.5f, 1};
    // Windows around samples 0, 2, 4, 6: {0 1 2} {2 3 4} {4 5 6} {6 7 8}
    const vector<float> expected = {0, 1, 2, 2, 3, 4, 4, 5, 6, 6, 7, 8};

    const vector<float> w = {1, 1, 1};
    EXPECT_EQ(compute_quantile_lod_reference(samples, 1, p, w, HyndmanFanMethodType::R7), expected);
    // Unweighted, window of 3 samples.
    EXPECT_EQ(compute_quantile_lod_reference(samples, 1, p, 3, HyndmanFanMethodType::R7), expected);
}

TEST(quantile_lod, reference_even_window)
{
    const vector<float> samples = {1, 2, 3, 4, 5};
    const vector<float> p = {0, 1};
    const vector<float> w = {1, 1};
    // step = 4, R = 2, windows {1 2} {5 0}
    EXPECT_EQ(compute_quantile_lod_reference(samples, 2, p, w, HyndmanFanMethodType::R7), (vector<float>{1, 2, 0, 5}));
}

TEST(quantile_lod, reference_lod0)
{
    const vector<float> samples = {3, -1, 2};
    const vector<float> p = {0, 0.5f, 1};
    // step = 1, window is a single sample.
    EXPECT_EQ(
      compute_quantile_lod_reference(samples, 0, p, 1, HyndmanFanMethodType::R8),
      (vector<float>{3, 3, 3, -1, -1, -1, 2, 2, 2})
    );
}

TEST(quantile_lod, optimized_equals_reference)
{
    std::mt19937 rng(42);
    std::normal_distribution<float> normal;
    std::uniform_real_distribution<float> uniform(0, 1);
    const vector<float> p = {0, 0.01f, 0.1f, 0.2f, 0.25f, 0.3f, 0.5f, 0.7f, 0.75f, 0.9f, 0.99f, 1};
    for (int t = 0; t < 400; ++t) {
        const auto S = size_t(1 + t % 97);
        const int lod_level = t % 6;
        const size_t step = size_t(1) << lod_level;
        // Window lengths around the interesting relations to step.
        const size_t Ws[] = {1, 2, step, 2 * step - 1, 2 * step, 3 * step + 1, std::max<size_t>(1, step / 2)};
        const auto W = Ws[size_t(t) % std::size(Ws)];
        const auto method = HyndmanFanMethodType(t % 3);

        vector<float> samples(S);
        for (auto& s : samples) {
            // Every 4th case has many ties.
            s = t % 4 == 0 ? std::round(normal(rng)) : normal(rng);
        }
        vector<float> weights(W);
        for (size_t k = 0; k < W; ++k) {
            // Every 3rd case has uniform weights, which hits the exact cumulative weight matches.
            weights[k] = t % 3 == 0 ? 0.5f : uniform(rng);
        }

        const auto ref = compute_quantile_lod_reference(samples, lod_level, p, weights, method);
        const auto opt = compute_quantile_lod_optimized(samples, lod_level, p, weights, method);
        ASSERT_EQ(opt.size(), ref.size());
        for (size_t k = 0; k < ref.size(); ++k) {
            ASSERT_NEAR(opt[k], ref[k], 1e-4f * (1 + std::abs(ref[k])))
              << "t = " << t << ", S = " << S << ", lod_level = " << lod_level << ", W = " << W << ", k = " << k;
        }
    }
}

TEST(quantile_lod, optimized_equals_reference_large)
{
    // Large enough for the multithreaded path and the radix sort, with ties and -0 values.
    std::mt19937 rng(7);
    std::normal_distribution<float> normal;
    std::uniform_real_distribution<float> uniform(0, 1);
    vector<float> samples(300'000);
    for (size_t i = 0; i < samples.size(); ++i) {
        const float v = normal(rng);
        samples[i] = i % 7 == 0 ? -0.0f : i % 3 == 0 ? std::round(v * 4) / 4 : v;
    }
    const vector<float> p = {0, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1};
    for (int lod_level : {3, 6, 8}) {
        const size_t step = size_t(1) << lod_level;
        for (size_t W : {2 * step - 1, 3 * step}) {
            vector<float> weights(W);
            for (auto& w : weights) {
                w = uniform(rng);
            }
            const auto method = HyndmanFanMethodType::R8;
            const auto ref = compute_quantile_lod_reference(samples, lod_level, p, weights, method);
            const auto opt = compute_quantile_lod_optimized(samples, lod_level, p, weights, method);
            ASSERT_EQ(opt.size(), ref.size());
            for (size_t k = 0; k < ref.size(); ++k) {
                ASSERT_NEAR(opt[k], ref[k], 1e-4f * (1 + std::abs(ref[k])))
                  << "lod_level = " << lod_level << ", W = " << W << ", k = " << k;
            }
        }
    }
}

namespace
{
vector<float> hann(size_t W)
{
    vector<float> w(W);
    for (size_t k = 0; k < W; ++k) {
        w[k] = float(0.5 - 0.5 * std::cos(2 * std::numbers::pi * double(k + 1) / double(W + 1)));
    }
    return w;
}
} // namespace

TEST(quantile_lod, decimated_level_0_equals_optimized)
{
    std::mt19937 rng(3);
    std::normal_distribution<float> normal;
    vector<float> samples(10'000);
    for (auto& s : samples) {
        s = normal(rng);
    }
    const vector<float> p = {0, 0.1f, 0.5f, 0.9f, 1};
    const auto w = hann(63);
    EXPECT_EQ(
      compute_quantile_lod_decimated(samples, 5, p, w, HyndmanFanMethodType::R8, 0),
      compute_quantile_lod_optimized(samples, 5, p, w, HyndmanFanMethodType::R8)
    );
}

TEST(quantile_lod, decimated_ramp)
{
    // On a ramp the quantiles of a window are positions within the window, so this checks the alignment of the
    // decimated windows and the mapping of the weights. Their error should be on the order of d samples.
    vector<float> samples(200'003);
    for (size_t k = 0; k < samples.size(); ++k) {
        samples[k] = float(k);
    }
    const vector<float> p = {0, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1};
    const int lod_level = 10;
    const size_t step = size_t(1) << lod_level;
    for (size_t W : {2 * step - 1, 2 * step, 3 * step + 5}) {
        const auto w = hann(W);
        const auto full = compute_quantile_lod_optimized(samples, lod_level, p, w, HyndmanFanMethodType::R8);
        for (int decimation_level : {1, 3, 5}) {
            const auto d = float(1 << decimation_level);
            const auto dec =
              compute_quantile_lod_decimated(samples, lod_level, p, w, HyndmanFanMethodType::R8, decimation_level);
            ASSERT_EQ(dec.size(), full.size());
            const size_t R = full.size() / p.size();
            double sum_diff = 0;
            size_t n = 0;
            for (size_t i = 0; i < R; ++i) {
                // Only windows inside the input, the zero padding makes a jump at the end of the ramp.
                if (i * step < W || (i * step + W) >= samples.size()) {
                    continue;
                }
                for (size_t m = 0; m < p.size(); ++m) {
                    const auto k = i * p.size() + m;
                    // The pick's jitter and the partially covered blocks at the window's ends (which still count for
                    // min/max) are both < d.
                    ASSERT_NEAR(dec[k], full[k], 2.5f * d)
                      << "W = " << W << ", decimation_level = " << decimation_level << ", i = " << i << ", m = " << m;
                    sum_diff += dec[k] - full[k];
                    ++n;
                }
            }
            // No systematic shift: a misalignment by one block would make this ~d.
            EXPECT_LT(std::abs(sum_diff / double(n)), 0.25 * d)
              << "W = " << W << ", decimation_level = " << decimation_level;
        }
    }
}

TEST(quantile_lod, decimated_noise)
{
    // On white noise the decimated quantiles are estimates of the same distribution from fewer samples.
    std::mt19937 rng(5);
    std::normal_distribution<float> normal;
    vector<float> samples(1 << 20);
    for (auto& s : samples) {
        s = normal(rng);
    }
    const vector<float> p = {0.1f, 0.25f, 0.5f, 0.75f, 0.9f};
    const int lod_level = 10;
    const auto w = hann(2 * (size_t(1) << lod_level) - 1);
    const auto full = compute_quantile_lod_optimized(samples, lod_level, p, w, HyndmanFanMethodType::R8);
    const auto dec = compute_quantile_lod_decimated(samples, lod_level, p, w, HyndmanFanMethodType::R8, 2);
    ASSERT_EQ(dec.size(), full.size());
    double sum_abs_diff = 0;
    for (size_t k = 0; k < full.size(); ++k) {
        // About 5 standard errors with ~340 effective samples per decimated window.
        ASSERT_NEAR(dec[k], full[k], 0.5f) << "k = " << k;
        sum_abs_diff += std::abs(dec[k] - full[k]);
    }
    EXPECT_LT(sum_abs_diff / double(full.size()), 0.1);
}

TEST(quantile_lod, optimized_range_tiles_equal_whole)
{
    std::mt19937 rng(11);
    std::normal_distribution<float> normal;
    vector<float> samples(200'000);
    for (size_t i = 0; i < samples.size(); ++i) {
        const float v = normal(rng);
        samples[i] = i % 3 == 0 ? std::round(v * 4) / 4 : v;
    }
    const vector<float> p = {0, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1};
    const size_t Q = p.size();
    const auto method = HyndmanFanMethodType::R8;
    for (int lod_level : {0, 5, 8}) {
        const size_t step = size_t(1) << lod_level;
        const size_t R = (samples.size() + step - 1) / step;
        for (size_t W : {2 * step - 1, 3 * step + 1}) {
            const auto w = hann(W);
            const auto whole = compute_quantile_lod_optimized(samples, lod_level, p, w, method);
            ASSERT_EQ(whole.size(), R * Q);

            EXPECT_TRUE(compute_quantile_lod_optimized(samples, lod_level, p, w, method, R / 2, R / 2).empty());

            // Tiles of varying sizes (single windows, small ones, and ones large enough for the multithreaded path),
            // which must give exactly the same values.
            vector<float> tiled;
            size_t i = 0;
            for (size_t t = 0; i < R; ++t) {
                const size_t sizes[] = {1, 7, 1000, 33, 25'000};
                const size_t i_end = std::min(R, i + sizes[t % std::size(sizes)]);
                // Also vary the number of threads: all, single (calling thread), 3.
                const size_t max_threads = t % 3 == 0 ? 0 : t % 3 == 1 ? 1 : 3;
                const auto tile =
                  compute_quantile_lod_optimized(samples, lod_level, p, w, method, i, i_end, max_threads);
                ASSERT_EQ(tile.size(), (i_end - i) * Q);
                tiled.insert(tiled.end(), tile.begin(), tile.end());
                i = i_end;
            }
            EXPECT_EQ(tiled, whole) << "lod_level = " << lod_level << ", W = " << W;
        }
    }
}

TEST(quantile_lod, reference_weighted_window_equals_quantile)
{
    // Each column is iosr::statistics::quantile of the zero padded window around samples[i * step].
    const vector<float> samples = {5, -2, 7, 1, 0.5f, 3, -4, 6, 2, 8, 1.5f};
    const vector<float> p = {0, 0.2f, 0.5f, 0.8f, 1};
    const vector<float> w = {0.1f, 0.5f, 1, 0.7f, 0.2f};
    const int lod_level = 1;
    const auto method = HyndmanFanMethodType::R8;
    const auto result = compute_quantile_lod_reference(samples, lod_level, p, w, method);
    const size_t R = (samples.size() + 1) / 2;
    ASSERT_EQ(result.size(), R * p.size());
    for (size_t i = 0; i < R; ++i) {
        vector<float> window;
        for (ptrdiff_t k = -2; k <= 2; ++k) {
            const auto ix = ptrdiff_t(2 * i) + k;
            window.push_back(0 <= ix && size_t(ix) < samples.size() ? samples[size_t(ix)] : 0.0f);
        }
        const auto q = iosr::statistics::quantile(window, p, method, w);
        for (size_t m = 0; m < p.size(); ++m) {
            EXPECT_EQ(result[i * p.size() + m], q[m]) << "i = " << i << ", m = " << m;
        }
    }
}

TEST(quantile_lod, empty_inputs)
{
    const vector<float> no_samples;
    const vector<float> samples = {1, 2, 3};
    const vector<float> p = {0, 0.5f, 1};
    const vector<float> no_p;
    const vector<float> w = {1, 1, 1};
    const auto method = HyndmanFanMethodType::R7;
    // No samples: R = 0.
    EXPECT_TRUE(compute_quantile_lod_reference(no_samples, 2, p, w, method).empty());
    EXPECT_TRUE(compute_quantile_lod_reference(no_samples, 2, p, 3, method).empty());
    EXPECT_TRUE(compute_quantile_lod_optimized(no_samples, 2, p, w, method).empty());
    EXPECT_TRUE(compute_quantile_lod_decimated(no_samples, 2, p, w, method, 1).empty());
    // No quantiles: Q = 0.
    EXPECT_TRUE(compute_quantile_lod_reference(samples, 0, no_p, w, method).empty());
    EXPECT_TRUE(compute_quantile_lod_optimized(samples, 0, no_p, w, method).empty());
    // A step larger than the input: a single window around samples[0].
    EXPECT_EQ(compute_quantile_lod_optimized(samples, 10, p, w, method), (vector<float>{0, 1, 2}));
    EXPECT_EQ(compute_quantile_lod_reference(samples, 10, p, w, method), (vector<float>{0, 1, 2}));
}

TEST(quantile_lod, optimized_with_zero_weights_equals_reference)
{
    // Zero weights (inside and at the ends of the window) don't move the cumulative weights.
    std::mt19937 rng(13);
    std::normal_distribution<float> normal;
    vector<float> samples(500);
    for (auto& s : samples) {
        s = normal(rng);
    }
    const vector<float> p = {0, 0.05f, 0.25f, 0.5f, 0.75f, 0.95f, 1};
    const vector<vector<float>> weight_sets = {
      {0, 1, 0, 1, 0},
      {0, 0, 1, 0.5f, 0.25f, 0, 0},
      {1, 0, 0, 0, 0, 0, 1},
      {0, 0, 0, 2, 0, 0, 0},
    };
    for (const auto& w : weight_sets) {
        for (int lod_level : {0, 1, 3}) {
            for (int method = 0; method < 3; ++method) {
                const auto ref = compute_quantile_lod_reference(samples, lod_level, p, w, HyndmanFanMethodType(method));
                const auto opt = compute_quantile_lod_optimized(samples, lod_level, p, w, HyndmanFanMethodType(method));
                ASSERT_EQ(opt.size(), ref.size());
                for (size_t k = 0; k < ref.size(); ++k) {
                    ASSERT_NEAR(opt[k], ref[k], 1e-5f * (1 + std::abs(ref[k])))
                      << "W = " << w.size() << ", lod_level = " << lod_level << ", method = " << method
                      << ", k = " << k;
                }
            }
        }
    }
}

TEST(quantile_lod, optimized_infinities_and_extremes)
{
    // The radix key orders the whole float range, including infinities and denormals.
    const float finite_specials[] = {
      std::numeric_limits<float>::max(),
      std::numeric_limits<float>::lowest(),
      std::numeric_limits<float>::denorm_min(),
      -std::numeric_limits<float>::denorm_min(),
      -0.0f,
      1e-30f,
      -1e30f,
    };
    std::mt19937 rng(17);
    for (const bool with_infinities : {false, true}) {
        vector<float> specials(std::begin(finite_specials), std::end(finite_specials));
        if (with_infinities) {
            specials.push_back(std::numeric_limits<float>::infinity());
            specials.push_back(-std::numeric_limits<float>::infinity());
        }
        std::uniform_int_distribution<size_t> pick(0, specials.size() - 1);
        vector<float> samples;
        for (int k = 0; k < 2000; ++k) {
            samples.push_back(specials[pick(rng)]);
        }
        // With infinities only the min and max are compared: the interpolation between infinities is NaN in the
        // reference, while the optimized one may pick the sample directly (the samples are only required to be
        // NaN-free). With R8 they are pure min/max.
        const auto p = with_infinities ? vector<float>{0, 1} : vector<float>{0, 0.1f, 0.5f, 0.9f, 1};
        for (size_t W : {9u, 65u, 200u}) {
            const vector<float> w(W, 1.0f);
            const auto ref = compute_quantile_lod_reference(samples, 2, p, w, HyndmanFanMethodType::R8);
            const auto opt = compute_quantile_lod_optimized(samples, 2, p, w, HyndmanFanMethodType::R8);
            ASSERT_EQ(opt.size(), ref.size());
            for (size_t k = 0; k < ref.size(); ++k) {
                ASSERT_NEAR(opt[k], ref[k], 1e-4f * std::abs(ref[k]))
                  << "with_infinities = " << with_infinities << ", W = " << W << ", k = " << k;
            }
        }
    }
}

TEST(quantile_lod, decimated_constant_signal)
{
    // Every pick of a constant signal is the constant, so only the zero padding at the ends can change the result.
    const vector<float> samples(10'000, 2.5f);
    const vector<float> p = {0.25f, 0.5f, 0.75f};
    const int lod_level = 6;
    const auto w = hann(127);
    const size_t step = size_t(1) << lod_level;
    for (int decimation_level : {1, 2, 4, 6}) {
        const auto dec =
          compute_quantile_lod_decimated(samples, lod_level, p, w, HyndmanFanMethodType::R8, decimation_level);
        const size_t R = (samples.size() + step - 1) / step;
        ASSERT_EQ(dec.size(), R * p.size());
        for (size_t i = 1; i + 1 < R; ++i) {
            for (size_t m = 0; m < p.size(); ++m) {
                ASSERT_EQ(dec[i * p.size() + m], 2.5f) << "decimation_level = " << decimation_level << ", i = " << i;
            }
        }
    }
}

#if GTEST_HAS_DEATH_TEST
TEST(quantile_lod_DeathTest, invalid_arguments)
{
    const vector<float> samples = {1, 2, 3, 4};
    const vector<float> p = {0.5f};
    const vector<float> w = {1, 1, 1};
    const vector<float> no_w;
    const vector<float> zero_w = {0, 0, 0};
    const auto method = HyndmanFanMethodType::R7;
    EXPECT_DEATH(std::ignore = compute_quantile_lod_reference(samples, -1, p, w, method), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_reference(samples, 63, p, w, method), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_reference(samples, 0, p, no_w, method), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_reference(samples, 0, p, size_t(0), method), "");

    EXPECT_DEATH(std::ignore = compute_quantile_lod_optimized(samples, -1, p, w, method), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_optimized(samples, 0, p, no_w, method), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_optimized(samples, 0, p, zero_w, method), "");
    const vector<float> bad_p = {1.5f};
    EXPECT_DEATH(std::ignore = compute_quantile_lod_optimized(samples, 0, bad_p, w, method), "");
    // 0 <= i_begin <= i_end <= R, R = 4.
    EXPECT_DEATH(std::ignore = compute_quantile_lod_optimized(samples, 0, p, w, method, 3, 2), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_optimized(samples, 0, p, w, method, 0, 5), "");

    EXPECT_DEATH(std::ignore = compute_quantile_lod_decimated(samples, 1, p, w, method, 2), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_decimated(samples, 1, p, w, method, -1), "");
    EXPECT_DEATH(std::ignore = compute_quantile_lod_decimated(samples, 1, p, no_w, method, 1), "");
}
#endif
