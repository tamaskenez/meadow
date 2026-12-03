#include <meadow/iosr_statistics_quantile.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace iosr::statistics
{
using detail::HyndmanFanMethod;

HyndmanFanMethod detail::hyndman_fan_method(HyndmanFanMethodType method)
{
    switch (method) {
    case HyndmanFanMethodType::R4:
        return {
          [](double N, double p) {
              return p < 1 / N;
          },
          [](double, double p) {
              return p == 1;
          },
          [](double N, double p) {
              return N * p;
          }
        };
    case HyndmanFanMethodType::R7:
        return {
          [](double, double) {
              return false;
          },
          [](double, double p) {
              return p == 1;
          },
          [](double N, double p) {
              return (N - 1) * p + 1;
          }
        };
    case HyndmanFanMethodType::R8:
        return {
          [](double N, double p) {
              return p < (2.0 / 3) / (N + 1.0 / 3);
          },
          [](double N, double p) {
              return p >= (N - 1.0 / 3) / (N + 1.0 / 3);
          },
          [](double N, double p) {
              return (N + 1.0 / 3) * p + 1.0 / 3;
          }
        };
    }
    CHECK(false);
    return {};
}

namespace
{
// Maps the unweighted 1-based index `huw` to a weighted 1-based index, using the cumulative weights (normalized to sum
// to N). Same as `weightedIndex` in the reference, except when `huw` equals one of the cumulative weights exactly: the
// reference skips that element and interpolates between its neighbours, here the index of that element is returned.
double weighted_index(double huw, span<const double> cumweights)
{
    // First element with cumweights[k] >= huw.
    const auto it = std::ranges::lower_bound(cumweights, huw);
    if (it == cumweights.begin() || it == cumweights.end()) {
        return huw;
    }
    const auto jj = it - cumweights.begin(); // 0-based
    if (*it == huw) {
        return double(jj + 1);
    }
    const auto ii = jj - 1;
    return double(ii + 1) + (huw - cumweights[size_t(ii)]) / (cumweights[size_t(jj)] - cumweights[size_t(ii)]);
}
} // namespace

vector<float> quantile(span<const float> x, span<const float> p, HyndmanFanMethodType method, span<const float> weights)
{
    CHECK(weights.empty() || weights.size() == x.size());
    CHECK(std::ranges::all_of(p, [](float pm) {
        return 0 <= pm && pm <= 1;
    }));

    const auto mf = detail::hyndman_fan_method(method);
    const bool weighted = !weights.empty();

    // Sort the non-NaN samples (together with their weights).
    vector<size_t> ind;
    ind.reserve(x.size());
    for (size_t i = 0; i < x.size(); ++i) {
        if (!std::isnan(x[i])) {
            ind.push_back(i);
        }
    }
    std::ranges::stable_sort(ind, [&x](size_t a, size_t b) {
        return x[a] < x[b];
    });

    const size_t N = ind.size();
    vector<double> xs(N);
    for (size_t k = 0; k < N; ++k) {
        xs[k] = x[ind[k]];
    }

    // Cumulative weights, normalized to sum to N.
    vector<double> cumweights;
    if (weighted) {
        cumweights.resize(N);
        double sum = 0;
        for (size_t k = 0; k < N; ++k) {
            sum += weights[ind[k]];
            cumweights[k] = sum;
        }
        for (auto& c : cumweights) {
            c *= double(N) / sum;
        }
    }

    vector<float> q(p.size());
    for (size_t m = 0; m < p.size(); ++m) {
        const double pm = p[m];
        if (N == 0) {
            q[m] = std::numeric_limits<float>::quiet_NaN();
        } else if (N == 1) {
            q[m] = float(xs[0]);
        } else if (mf.min_con(double(N), pm)) {
            q[m] = float(xs.front());
        } else if (mf.max_con(double(N), pm)) {
            q[m] = float(xs.back());
        } else {
            const double huw = mf.h(double(N), pm);
            const double hw = weighted ? weighted_index(huw, cumweights) : huw;
            // Qp: linear interpolation between x(floor(h)) and x(floor(h) + 1), 1-based.
            const double fh = std::floor(hw);
            const auto k = std::clamp(size_t(fh), size_t(1), N) - 1; // 0-based
            const double lo = xs[k];
            const double hi = xs[std::min(k + 1, N - 1)];
            q[m] = float(lo + (hw - fh) * (hi - lo));
        }
    }
    return q;
}
} // namespace iosr::statistics
