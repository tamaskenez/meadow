#include "meadow/finance.h"

#include <gtest/gtest.h>

#include <cmath>

namespace
{
const vector<double> k_asset_returns{0.01, 0.02, -0.01, 0.03};
const vector<double> k_riskless_returns{0.001, 0.002, 0.001, 0.0015};

vector<double> toReturnFactors(span<const double> returns)
{
    vector<double> result;
    for (auto r : returns) {
        result.push_back(1.0 + r);
    }
    return result;
}
} // namespace

TEST(finance, sharpe_arithmetic)
{
    EXPECT_NEAR(sharpe(k_asset_returns, k_riskless_returns), 0.6635880662253102, 1e-12);
}

TEST(finance, sharpe_annualized)
{
    EXPECT_NEAR(sharpe(k_asset_returns, k_riskless_returns, 12.0), 2.298736491997236, 1e-12);
}

TEST(finance, sharpe_return_factor_input)
{
    const auto asset = toReturnFactors(k_asset_returns);
    const auto riskless = toReturnFactors(k_riskless_returns);
    EXPECT_NEAR(sharpe(asset, riskless, 1.0, SharpeInputType::return_factor), 0.6635880662253102, 1e-12);
}

TEST(finance, sharpe_geometric)
{
    EXPECT_NEAR(
      sharpe(k_asset_returns, k_riskless_returns, 1.0, SharpeInputType::return_, SharpeAggregation::geometric),
      0.658703604663648,
      1e-12
    );
}

TEST(finance, sharpe_constant_excess_return)
{
    const vector<double> asset{0.01, 0.01};
    const vector<double> riskless{0.001, 0.001};
    EXPECT_EQ(sharpe(asset, riskless), INFINITY);
}

TEST(finance, sharpe_scalar_riskless)
{
    // Same as a constant riskless span.
    const double rf = 0.0015;
    const vector<double> riskless(k_asset_returns.size(), rf);
    const double expected = sharpe(k_asset_returns, riskless);
    EXPECT_DOUBLE_EQ(sharpe(k_asset_returns, rf), expected);
    // mean(asset - rf) / std(asset - rf): (0.0125 - 0.0015) / std([0.01 0.02 -0.01 0.03]).
    EXPECT_NEAR(expected, 0.011 / 0.017078251276599, 1e-12);
    EXPECT_DOUBLE_EQ(sharpe(k_asset_returns, rf, 252.0), expected * sqrt(252.0));

    const auto asset_factors = toReturnFactors(k_asset_returns);
    EXPECT_DOUBLE_EQ(sharpe(asset_factors, 1.0 + rf, 1.0, SharpeInputType::return_factor), expected);
    for (auto aggregation : {SharpeAggregation::arithmetic, SharpeAggregation::geometric}) {
        EXPECT_DOUBLE_EQ(
          sharpe(k_asset_returns, rf, 4.0, SharpeInputType::return_, aggregation),
          sharpe(k_asset_returns, riskless, 4.0, SharpeInputType::return_, aggregation)
        );
    }
}

TEST(finance, sharpe_geometric_return_factor_input)
{
    const auto asset = toReturnFactors(k_asset_returns);
    const auto riskless = toReturnFactors(k_riskless_returns);
    EXPECT_NEAR(
      sharpe(asset, riskless, 1.0, SharpeInputType::return_factor, SharpeAggregation::geometric),
      0.658703604663648,
      1e-12
    );
}

TEST(finance, sharpe_sign_and_degenerate)
{
    // Swapping the asset and the riskless asset negates the ratio (arithmetic).
    EXPECT_DOUBLE_EQ(sharpe(k_riskless_returns, k_asset_returns), -sharpe(k_asset_returns, k_riskless_returns));
    // Constant negative excess return.
    EXPECT_EQ(sharpe(vector<double>({0.0, 0.0}), 0.01), -INFINITY);
    // Zero excess return: 0 / 0.
    EXPECT_TRUE(std::isnan(sharpe(vector<double>({0.01, 0.01}), 0.01)));
}

#if GTEST_HAS_DEATH_TEST
TEST(finance, sharpe_invalid_arguments_die)
{
    const vector<double> one{0.01};
    EXPECT_DEATH((void)sharpe(k_asset_returns, span<const double>(k_riskless_returns).first(3)), "");
    EXPECT_DEATH((void)sharpe(one, one), "");
    EXPECT_DEATH((void)sharpe(one, 0.0), "");
    EXPECT_DEATH((void)sharpe(k_asset_returns, k_riskless_returns, 0.0), "");
    EXPECT_DEATH((void)sharpe(k_asset_returns, 0.0, -1.0), "");
}
#endif

#if !defined(NDEBUG) && GTEST_HAS_DEATH_TEST
TEST(finance, sharpe_non_finite_excess_return_asserts)
{
    EXPECT_DEATH((void)sharpe(vector<double>({0.01, NAN}), 0.0), "");
    EXPECT_DEATH((void)sharpe(vector<double>({0.01, INFINITY}), 0.0), "");
    // Geometric aggregation needs positive return factors.
    EXPECT_DEATH(
      (void)sharpe(vector<double>({0.01, -1.0}), 0.0, 1.0, SharpeInputType::return_, SharpeAggregation::geometric), ""
    );
    EXPECT_DEATH(
      (void)sharpe(vector<double>({1.01, 0.0}), 1.0, 1.0, SharpeInputType::return_factor, SharpeAggregation::geometric),
      ""
    );
}
#endif
