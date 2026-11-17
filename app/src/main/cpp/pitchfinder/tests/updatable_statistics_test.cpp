#include <gtest/gtest.h>

#include "pitchfinder/updatable_statistics.h"

#include <cmath>
#include <numeric>

TEST(UpdatableStatistics, Simple) {
  pitchfinder::UpdatableStatistics stat;
  EXPECT_EQ(0, stat.mean());
  EXPECT_EQ(0, stat.variance());

  stat.update(4.0, 0.456);
  EXPECT_EQ(4.0, stat.mean());
  EXPECT_EQ(0.0, stat.variance());
}

TEST(UpdatableStatistics, Const) {
  const float value = 40.0;
  pitchfinder::UpdatableStatistics stat;
  for (std::size_t i = 0; i < 100; ++i)
    stat.update(value, 1.0);

  EXPECT_NEAR(value, stat.mean(), 1e-12 * value);
  EXPECT_NEAR(0.0f, stat.variance(), 1e-12 * value);
}

TEST(UpdatableStatistics, Numbers) {
  std::vector<float> values{3.0, 4.3, 6.5, 2.1, 4.3};
  const auto mean =
      std::accumulate(values.begin(), values.end(), float{0}) / values.size();
  float variance{0};
  for (auto v : values) {
    variance += std::pow(v - mean, 2);
  }
  variance /= values.size();

  pitchfinder::UpdatableStatistics stat;
  for (auto v : values)
    stat.update(v, 1.0f);

  EXPECT_NEAR(mean, stat.mean(), 1e-8 * std::abs(mean));
  EXPECT_NEAR(variance, stat.variance(), 1e-8f * variance);
}

TEST(UpdatableStatistics, NumbersAndWeights) {
  const std::vector<float> values{3.0, 4.3, 6.5, 2.1, 4.3};
  const std::vector<float> weights{0.1, 0.4, 3.1, 0.2, 0.9};

  const auto weight_sum =
      std::accumulate(weights.begin(), weights.end(), float{0});
  const auto mean = std::inner_product(values.begin(), values.end(),
                                       weights.begin(), float{0}) /
                    weight_sum;

  float variance{0};
  for (std::size_t i = 0; i < weights.size(); ++i)
    variance += weights[i] * std::pow(values[i] - mean, 2);
  variance /= weight_sum;

  pitchfinder::UpdatableStatistics stat;
  for (std::size_t i = 0; i < weights.size(); ++i)
    stat.update(values[i], weights[i]);

  EXPECT_NEAR(mean, stat.mean(), 1e-8 * std::abs(mean));
  EXPECT_NEAR(variance, stat.variance(), 1e-7 * variance);
  EXPECT_NEAR(std::sqrt(variance), stat.stddev(), 1e-7 * std::sqrt(variance));
}
