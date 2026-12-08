#include "meadow/dsp/PowerFilterBank.h"
#include "meadow/math.h"
#include "meadow/matlab.h"
#include "meadow/matlab_signal.h"

#include <gtest/gtest.h>

#include <chrono>
#include <random>

namespace
{
constexpr double k_sample_rate = 48000;
constexpr size_t k_block_size = 512;

// Feeds a sine to the filter bank for `duration_sec` and returns the band powers averaged over the last quarter.
template<class IOFloat, class ProcFloat>
vector<double>
measure_sine(PowerFilterBank<IOFloat, ProcFloat>& pfb, double freq_hz, double amplitude, double duration_sec = 1.0)
{
    pfb.reset();
    const auto num_blocks = iround<size_t>(duration_sec * k_sample_rate / ifcast<double>(k_block_size));
    const auto first_measured_block = num_blocks * 3 / 4;
    vector<IOFloat> block(k_block_size);
    vector<double> sum(pfb.num_bands(), 0.0);
    size_t n = 0;
    for (size_t bi = 0; bi < num_blocks; ++bi) {
        for (auto& x : block) {
            x = static_cast<IOFloat>(amplitude * std::sin(2 * num::pi * freq_hz * ifcast<double>(n++) / k_sample_rate));
        }
        pfb.process_block(block);
        if (bi >= first_measured_block) {
            for (size_t k = 0; k < sum.size(); ++k) {
                sum[k] += pfb.band_powers()[k];
            }
        }
    }
    for (auto& s : sum) {
        s /= ifcast<double>(num_blocks - first_measured_block);
    }
    return sum;
}

double power_db(double power)
{
    return matlab::pow2db(power);
}
} // namespace

TEST(PowerFilterBank, band_freqs)
{
    const PowerFilterBank<double> pfb(20, 20000, 3, 4, 4.32, 10, 50);
    ASSERT_EQ(pfb.num_bands(), 30);
    EXPECT_DOUBLE_EQ(pfb.band_freqs().front(), 20);
    EXPECT_NEAR(pfb.band_freqs().back(), 20 * std::exp2(29.0 / 3), 1e-9);

    const PowerFilterBank<double> pfb2(125, 1000, 1, 4, 1.41, 10, 50);
    ASSERT_EQ(pfb2.num_bands(), 4);
    EXPECT_NEAR(pfb2.band_freqs().back(), 1000, 1e-9);
}

TEST(PowerFilterBank, Q_for_bands_per_octave)
{
    // One octave: edges at f0 / sqrt(2) and f0 * sqrt(2), bandwidth f0 / sqrt(2).
    EXPECT_NEAR(PowerFilterBank<double>::Q_for_bands_per_octave(1), std::sqrt(2.0), 1e-12);
    EXPECT_NEAR(PowerFilterBank<double>::Q_for_bands_per_octave(3), 4.3185, 1e-4);
}

TEST(PowerFilterBank, response_at_center_and_band_edges)
{
    constexpr double f0 = 1000;
    constexpr double A = 0.5;
    const double sine_power = A * A / 2;
    const double Q = PowerFilterBank<double>::Q_for_bands_per_octave(3);
    // -3 dB edges of the analog bandpass. Prewarping at 1 kHz / 48 kHz barely changes them.
    const double f_lo = f0 * (std::sqrt(1 + 1 / (4 * Q * Q)) - 1 / (2 * Q));
    const double f_hi = f0 * (std::sqrt(1 + 1 / (4 * Q * Q)) + 1 / (2 * Q));
    for (int order = 2; order <= PowerFilterBank<double>::k_max_bp_filter_order; order += 2) {
        SCOPED_TRACE(format("order = {}", order));
        PowerFilterBank<double> pfb(f0, f0, 1, order, Q, 100, 1000);
        pfb.prepare_to_play(k_sample_rate);
        EXPECT_NEAR(power_db(measure_sine(pfb, f0, A)[0]), power_db(sine_power), 0.05);
        EXPECT_NEAR(power_db(measure_sine(pfb, f_lo, A)[0]), power_db(sine_power) - 3.0103, 0.1);
        EXPECT_NEAR(power_db(measure_sine(pfb, f_hi, A)[0]), power_db(sine_power) - 3.0103, 0.1);
    }
}

TEST(PowerFilterBank, higher_order_is_more_selective)
{
    constexpr double f0 = 1000;
    const double Q = PowerFilterBank<double>::Q_for_bands_per_octave(3);
    double prev_lo = 0, prev_hi = 0;
    for (int order = 2; order <= PowerFilterBank<double>::k_max_bp_filter_order; order += 2) {
        SCOPED_TRACE(format("order = {}", order));
        PowerFilterBank<double> pfb(f0, f0, 1, order, Q, 100, 1000);
        pfb.prepare_to_play(k_sample_rate);
        const auto lo = power_db(measure_sine(pfb, f0 / 2, 1.0)[0]);
        const auto hi = power_db(measure_sine(pfb, f0 * 2, 1.0)[0]);
        EXPECT_LT(lo, -15);
        EXPECT_LT(hi, -15);
        if (order > 2) {
            EXPECT_LT(lo, prev_lo - 10);
            EXPECT_LT(hi, prev_hi - 10);
        }
        prev_lo = lo;
        prev_hi = hi;
    }
}

template<class ProcFloat>
void test_sine_peaks_in_its_band()
{
    using PFB = PowerFilterBank<float, ProcFloat>;
    PFB pfb(20, 20000, 3, 6, PFB::Q_for_bands_per_octave(3), 10, 50);
    pfb.prepare_to_play(k_sample_rate);
    for (const size_t k : {3u, 15u, 28u}) {
        const auto f = pfb.band_freqs()[k];
        SCOPED_TRACE(format("f = {}", f));
        const auto powers = measure_sine(pfb, f, 0.5, 2.0);
        EXPECT_EQ(std::ranges::max_element(powers) - powers.begin(), k);
        EXPECT_NEAR(power_db(powers[k]), power_db(0.125), 0.2);
    }
}

TEST(PowerFilterBank, sine_peaks_in_its_band)
{
    test_sine_peaks_in_its_band<double>();
}

TEST(PowerFilterBank, sine_peaks_in_its_band_float_processing)
{
    test_sine_peaks_in_its_band<float>();
}

TEST(PowerFilterBank, bands_near_nyquist_are_inactive)
{
    PowerFilterBank<double> pfb(1000, 32000, 1, 4, 1.41, 10, 10);
    pfb.prepare_to_play(k_sample_rate);
    ASSERT_EQ(pfb.num_bands(), 6);
    const auto powers = measure_sine(pfb, 16000, 0.5, 0.1);
    EXPECT_GT(powers[4], 0);   // 16 kHz
    EXPECT_EQ(powers[5], 0.0); // 32 kHz, above Nyquist
}

// Without the low-pass, the powers of the real and imaginary parts of a complex exponential (two banks) add up to its
// squared amplitude, sample by sample.
TEST(PowerFilterBank, no_lpf_complex_exponential_has_constant_power)
{
    const double f0 = 1000, amplitude = 0.5;
    PowerFilterBank<double> re_bank(f0, f0, 1, 4, 10), im_bank(f0, f0, 1, 4, 10);
    re_bank.prepare_to_play(k_sample_rate);
    im_bank.prepare_to_play(k_sample_rate);
    for (size_t n = 0; n < 48000; ++n) {
        const auto phase = 2 * num::pi * f0 * ifcast<double>(n) / k_sample_rate;
        const array<double, 1> re{amplitude * std::cos(phase)}, im{amplitude * std::sin(phase)};
        re_bank.process_block(re);
        im_bank.process_block(im);
        if (n >= 24000) {
            ASSERT_NEAR(re_bank.band_powers()[0] + im_bank.band_powers()[0], amplitude * amplitude, 1e-6)
              << format("n = {}", n);
        }
    }
}

// The processing of each number of lanes must match the scalar processing (1 lane).
TEST(PowerFilterBank, lanes_match_scalar)
{
    using PFB = PowerFilterBank<double, double>;
    std::mt19937 rng(1);
    std::normal_distribution<double> dist(0, 0.3);
    vector<double> noise(4000);
    for (auto& x : noise) {
        x = dist(rng);
    }
    for (int order = 2; order <= PFB::k_max_bp_filter_order; order += 2) {
        // 30 bands: the last block is partially filled for every number of lanes > 1.
        PFB pfb(20, 20000, 3, order, PFB::Q_for_bands_per_octave(3), 10, 50);
        pfb.prepare_to_play(k_sample_rate);
        pfb.set_lanes(1);
        pfb.process_block(noise);
        const vector<double> expected(pfb.band_powers().begin(), pfb.band_powers().end());
        for (const auto lanes : PFB::k_supported_lanes) {
            SCOPED_TRACE(format("order = {}, lanes = {}", order, lanes));
            pfb.reset();
            pfb.set_lanes(lanes);
            pfb.process_block(noise);
            for (size_t k = 0; k < expected.size(); ++k) {
                EXPECT_NEAR(pfb.band_powers()[k], expected[k], 1e-12 * expected[k]) << format("band {}", k);
            }
        }
    }
}

// Prints the processing time per band and sample for each number of sections and lanes. Run in a release build.
TEST(PowerFilterBank, DISABLED_benchmark_lanes)
{
    using PFB = PowerFilterBank<float, float>;
    constexpr double bands_per_octave = 12;
    constexpr size_t block_size = 1600;
    constexpr size_t num_blocks = 300;
    std::mt19937 rng(1);
    std::normal_distribution<float> dist(0, 0.3f);
    vector<float> noise(block_size);
    for (auto& x : noise) {
        x = dist(rng);
    }
    println("ns / (band * sample), {} bands/octave, 20 Hz - 20 kHz, {} Hz", bands_per_octave, k_sample_rate);
    print("{:>8}", "lanes");
    for (const auto lanes : PFB::k_supported_lanes) {
        print("{:>8}", lanes);
    }
    println("");
    for (int order = 2; order <= PFB::k_max_bp_filter_order; order += 2) {
        PFB pfb(20, 20000, bands_per_octave, order, PFB::Q_for_bands_per_octave(bands_per_octave), 10, 50);
        pfb.prepare_to_play(k_sample_rate);
        print("{:>8}", format("NS={}", order / 2));
        for (const auto lanes : PFB::k_supported_lanes) {
            pfb.reset();
            pfb.set_lanes(lanes);
            pfb.process_block(noise); // Warm-up.
            const auto t0 = std::chrono::steady_clock::now();
            for (size_t i = 0; i < num_blocks; ++i) {
                pfb.process_block(noise);
            }
            const auto t1 = std::chrono::steady_clock::now();
            const auto ns = std::chrono::duration<double, std::nano>(t1 - t0).count();
            print("{:>8.3f}", ns / ifcast<double>(num_blocks * block_size * pfb.num_bands()));
        }
        println("");
    }
}

TEST(PowerFilterBank, DISABLED_playground_envelope)
{
    constexpr double k_band_freq_hz = 1140.0;
    constexpr double k_sine_freq_hz = 1140.0;
    const double k_amplitude = sqrt(2.0);
    const auto Q = PowerFilterBank<double>::Q_for_bands_per_octave(3.0);

    PowerFilterBank<double> pfb(k_band_freq_hz, k_band_freq_hz, 1, 4, Q, 5, 100);
    pfb.prepare_to_play(k_sample_rate);
    constexpr double duration_sec = 0.2;
    const auto max_signal_n = iround<size_t>(duration_sec / 2 * k_sample_rate);
    const auto block_size = iround<size_t>(k_sample_rate / 1000.0);
    const auto num_blocks = iround<size_t>(duration_sec * k_sample_rate / ifcast<double>(block_size));
    vector<double> block(block_size);
    vector<double> power_seq;
    power_seq.reserve(num_blocks);
    size_t n = 0;
    for (size_t bi = 0; bi < num_blocks; ++bi) {
        for (auto& x : block) {
            if (n < max_signal_n) {
                x = k_amplitude * std::sin(2 * num::pi * k_sine_freq_hz * ifcast<double>(n++) / k_sample_rate);
            } else {
                x = 0;
            }
        }
        pfb.process_block(block);
        power_seq.push_back(pfb.band_powers()[0]);
    }

    matlab::save_ascii("/tmp/pf.m", span(power_seq)).value();
}

TEST(PowerFilterBank, single_band_and_initial_powers)
{
    // lo == hi gives a single band, a range just below an octave doesn't include the next one.
    const PowerFilterBank<double> one(440, 440, 12, 2, 5);
    ASSERT_EQ(one.num_bands(), 1);
    EXPECT_EQ(one.band_freqs()[0], 440);
    const PowerFilterBank<double> almost(100, 199.9, 1, 2, 5);
    EXPECT_EQ(almost.num_bands(), 1);
    // Exactly an octave (rounding of log2 is tolerated).
    const PowerFilterBank<double> octave(100, 200, 12, 2, 5);
    EXPECT_EQ(octave.num_bands(), 13);
    EXPECT_NEAR(octave.band_freqs().back(), 200, 1e-9);

    // The powers are zero before processing.
    PowerFilterBank<float, float> pfb(100, 1000, 3, 4, 4.32, 10, 50);
    ASSERT_EQ(pfb.band_powers().size(), pfb.num_bands());
    for (const auto p : pfb.band_powers()) {
        EXPECT_EQ(p, 0.0f);
    }
    pfb.prepare_to_play(k_sample_rate);
    for (const auto p : pfb.band_powers()) {
        EXPECT_EQ(p, 0.0f);
    }
}

TEST(PowerFilterBank, Q_for_bands_per_octave_band_edges)
{
    // The -3 dB edges of adjacent bands meet at the geometric midpoint.
    for (const double bpo : {1.0, 3.0, 12.0, 24.0}) {
        const auto Q = PowerFilterBank<double>::Q_for_bands_per_octave(bpo);
        const auto f_hi = std::sqrt(1 + 1 / (4 * Q * Q)) + 1 / (2 * Q); // Upper edge for f0 = 1.
        EXPECT_NEAR(f_hi, std::exp2(0.5 / bpo), 1e-12) << "bpo = " << bpo;
    }
    // More bands per octave: narrower bands.
    EXPECT_LT(PowerFilterBank<double>::Q_for_bands_per_octave(3), PowerFilterBank<double>::Q_for_bands_per_octave(12));
}

// Processing in blocks of any size gives the same result as one block, and reset() restores the initial state.
TEST(PowerFilterBank, block_size_invariance_and_reset)
{
    using PFB = PowerFilterBank<double, double>;
    std::mt19937 rng(2);
    std::normal_distribution<double> dist(0, 0.3);
    vector<double> noise(3000);
    for (auto& x : noise) {
        x = dist(rng);
    }
    for (const bool with_lpf : {false, true}) {
        SCOPED_TRACE(format("with_lpf = {}", with_lpf));
        auto pfb = with_lpf ? PFB(50, 16000, 2, 6, PFB::Q_for_bands_per_octave(2), 10, 50)
                            : PFB(50, 16000, 2, 6, PFB::Q_for_bands_per_octave(2));
        pfb.prepare_to_play(k_sample_rate);
        pfb.process_block(noise);
        const vector<double> expected(pfb.band_powers().begin(), pfb.band_powers().end());

        pfb.reset();
        for (const auto p : pfb.band_powers()) {
            EXPECT_EQ(p, 0.0);
        }
        span<const double> rest = noise;
        for (size_t n = 1; !rest.empty(); n = n * 3 + 1) {
            const auto len = std::min(n, rest.size());
            pfb.process_block(rest.first(len));
            rest = rest.subspan(len);
            // An empty block doesn't change anything.
            pfb.process_block({});
        }
        for (size_t k = 0; k < expected.size(); ++k) {
            EXPECT_NEAR(pfb.band_powers()[k], expected[k], 1e-12 * expected[k]) << format("band {}", k);
        }

        // prepare_to_play also resets, with the same sample rate the result is the same.
        pfb.prepare_to_play(k_sample_rate);
        pfb.process_block(noise);
        for (size_t k = 0; k < expected.size(); ++k) {
            EXPECT_EQ(pfb.band_powers()[k], expected[k]) << format("band {}", k);
        }
    }
}

TEST(PowerFilterBank, prepare_to_play_with_other_sample_rate)
{
    // The band frequencies are in Hz, so a sine at a band frequency peaks in that band at any sample rate. At 16 kHz
    // the bands at or above 0.95 * 8 kHz are inactive.
    using PFB = PowerFilterBank<double>;
    PFB pfb(125, 16000, 1, 4, PFB::Q_for_bands_per_octave(1), 10, 50);
    ASSERT_EQ(pfb.num_bands(), 8);
    for (const double fs : {16000.0, 44100.0, 96000.0}) {
        SCOPED_TRACE(format("fs = {}", fs));
        pfb.prepare_to_play(fs);
        vector<double> block(iround<size_t>(fs));
        for (size_t n = 0; n < block.size(); ++n) {
            block[n] = 0.5 * std::sin(2 * num::pi * 1000 * ifcast<double>(n) / fs);
        }
        pfb.process_block(block);
        const auto powers = pfb.band_powers();
        EXPECT_EQ(std::ranges::max_element(powers) - powers.begin(), 3); // 1 kHz
        EXPECT_NEAR(power_db(powers[3]), power_db(0.125), 0.5);
        for (size_t k = 0; k < pfb.num_bands(); ++k) {
            if (pfb.band_freqs()[k] >= PFB::k_max_band_freq_nyquist_ratio * fs / 2) {
                EXPECT_EQ(powers[k], 0.0) << format("band {}", k);
            } else {
                EXPECT_GT(powers[k], 0.0) << format("band {}", k);
            }
        }
    }
}

// A lower power low-pass cutoff gives less ripple (at twice the sine frequency) in the power estimate.
TEST(PowerFilterBank, lpf_smooths_power)
{
    constexpr double f0 = 200;
    const auto ripple = [&](double lpf_freq_ratio, double max_lpf_freq_hz) {
        PowerFilterBank<double> pfb(f0, f0, 1, 4, 4, lpf_freq_ratio, max_lpf_freq_hz);
        pfb.prepare_to_play(k_sample_rate);
        double lo = INFINITY, hi = -INFINITY;
        for (size_t n = 0; n < 96000; ++n) {
            const array<double, 1> x{std::sin(2 * num::pi * f0 * ifcast<double>(n) / k_sample_rate)};
            pfb.process_block(x);
            if (n >= 72000) {
                lo = std::min(lo, pfb.band_powers()[0]);
                hi = std::max(hi, pfb.band_powers()[0]);
            }
        }
        // The mean is the sine's power.
        EXPECT_NEAR((lo + hi) / 2, 0.5, 0.05) << format("ratio = {}, max = {}", lpf_freq_ratio, max_lpf_freq_hz);
        return hi - lo;
    };
    const auto r1 = ripple(1, 1e6);   // 200 Hz cutoff.
    const auto r10 = ripple(10, 1e6); // 20 Hz.
    const auto r_max = ripple(1, 2);  // Limited by max_lpf_freq_hz to 2 Hz.
    EXPECT_GT(r1, 0.2);
    EXPECT_LT(r10, r1 / 5);
    EXPECT_LT(r_max, r10 / 5);
}

// After the input stops, the states decay and are flushed to zero, so the powers become exactly zero.
template<class ProcFloat>
void test_silence_flushes_to_zero()
{
    for (const bool with_lpf : {false, true}) {
        SCOPED_TRACE(format("with_lpf = {}", with_lpf));
        using PFB = PowerFilterBank<float, ProcFloat>;
        auto pfb = with_lpf ? PFB(500, 2000, 1, 4, 2, 1, 1000) : PFB(500, 2000, 1, 4, 2);
        pfb.prepare_to_play(k_sample_rate);
        vector<float> block(k_block_size);
        for (size_t n = 0; n < block.size(); ++n) {
            block[n] = float(std::sin(2 * num::pi * 1000 * ifcast<double>(n) / k_sample_rate));
        }
        pfb.process_block(block);
        EXPECT_GT(pfb.band_powers()[1], 0.01);
        std::ranges::fill(block, 0.0f);
        // float: ~40 time constants, double: ~350.
        for (int i = 0; i < 400; ++i) {
            pfb.process_block(block);
        }
        for (size_t k = 0; k < pfb.num_bands(); ++k) {
            EXPECT_EQ(pfb.band_powers()[k], ProcFloat(0)) << format("band {}", k);
        }
    }
}

TEST(PowerFilterBank, silence_flushes_to_zero)
{
    test_silence_flushes_to_zero<float>();
    test_silence_flushes_to_zero<double>();
}

namespace
{
template<class IOFloat, class ProcFloat>
vector<double> noise_powers()
{
    PowerFilterBank<IOFloat, ProcFloat> pfb(100, 4000, 1, 4, 1.41, 10, 50);
    pfb.prepare_to_play(k_sample_rate);
    std::mt19937 rng(3);
    std::normal_distribution<double> dist(0, 0.3);
    vector<IOFloat> noise(4800);
    for (auto& x : noise) {
        x = static_cast<IOFloat>(dist(rng));
    }
    pfb.process_block(noise);
    return {pfb.band_powers().begin(), pfb.band_powers().end()};
}
} // namespace

// All instantiations give about the same powers.
TEST(PowerFilterBank, all_instantiations_agree)
{
    const auto expected = noise_powers<double, double>();
    const vector<vector<double>> others = {
      noise_powers<double, float>(), noise_powers<float, double>(), noise_powers<float, float>()
    };
    for (size_t i = 0; i < others.size(); ++i) {
        ASSERT_EQ(others[i].size(), expected.size());
        for (size_t k = 0; k < expected.size(); ++k) {
            EXPECT_GT(expected[k], 0);
            EXPECT_NEAR(others[i][k], expected[k], 1e-3 * expected[k]) << format("i = {}, band {}", i, k);
        }
    }
}

#if GTEST_HAS_DEATH_TEST
TEST(PowerFilterBankDeathTest, invalid_arguments)
{
    // The conditions are matched, not the messages: without absl, CHECK ignores the message.
    using PFB = PowerFilterBank<float>;
    EXPECT_DEATH(PFB(0, 1000, 1, 4, 2), "lo_freq_hz <= hi_freq_hz");
    EXPECT_DEATH(PFB(1000, 999, 1, 4, 2), "lo_freq_hz <= hi_freq_hz");
    EXPECT_DEATH(PFB(100, 1000, 0, 4, 2), "bands_per_octave > 0");
    EXPECT_DEATH(PFB(100, 1000, 1, 0, 2), "bp_filter_order % 2 == 0");
    EXPECT_DEATH(PFB(100, 1000, 1, 3, 2), "bp_filter_order % 2 == 0");
    EXPECT_DEATH(PFB(100, 1000, 1, PFB::k_max_bp_filter_order + 2, 2), "bp_filter_order % 2 == 0");
    EXPECT_DEATH(PFB(100, 1000, 1, 4, 0.5), "Q > 0.5");
    EXPECT_DEATH(PFB(100, 1000, 1, 4, 2, 0, 50), "lpf_freq_ratio > 0");
    EXPECT_DEATH(PFB(100, 1000, 1, 4, 2, 10, 0), "max_lpf_freq_hz > 0");

    PFB pfb(100, 1000, 1, 4, 2);
    EXPECT_DEATH(pfb.prepare_to_play(0), "sample_rate_arg > 0");
    EXPECT_DEATH(pfb.set_lanes(2), "lanes == 0");
    pfb.set_lanes(0); // Restores the default.
    pfb.set_lanes(64);
}
#endif

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(PowerFilterBankDeathTest, process_block_before_prepare_to_play_asserts)
{
    PowerFilterBank<float> pfb(100, 1000, 1, 4, 2);
    const array<float, 1> x{1};
    EXPECT_DEATH(pfb.process_block(x), "");
}
#endif
