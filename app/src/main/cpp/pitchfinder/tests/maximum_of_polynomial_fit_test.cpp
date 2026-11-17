#include "pitchfinder/maximum_of_polynomial_fit.h"
#include <gtest/gtest.h>

#include <cmath>

TEST(MaxPolyFit, P1) {
  auto f = [](float x) { return std::pow(x - 5, 2) + 8; };

  float dx = 2;
  for (float x1 = 0; x1 < 10; x1 += 0.4) {
    auto res = pitchfinder::compute_extremum_of_polynomial_fit(
        f(x1 - dx), f(x1), f(x1 + dx), x1, dx);
    EXPECT_NEAR(res.first, float{5}, 1e-5);
    EXPECT_NEAR(res.second, float{8}, 1e-5);
  }
}

TEST(MaxPolyFit, P2) {
  auto f = [](float x) { return -std::pow(x - 5, 2) + 8; };

  float dx = 2;
  for (float x1 = 0; x1 < 10; x1 += 0.4) {
    auto res = pitchfinder::compute_extremum_of_polynomial_fit(
        f(x1 - dx), f(x1), f(x1 + dx), x1, dx);
    EXPECT_NEAR(res.first, float{5}, 1e-4);
    EXPECT_NEAR(res.second, float{8}, 1e-4);
  }
}

TEST(MaxPolyFit, Linear) {
  auto f = [](float x) { return x - 5 + 8; };

  auto res =
      pitchfinder::compute_extremum_of_polynomial_fit(f(3), f(5), f(7), 5, 2);
  EXPECT_NEAR(res.first, float{5}, 1e-8);
  EXPECT_NEAR(res.second, f(5), 1e-8);
}

TEST(MaxPolyFit, Array) {
  auto f = [](float x) { return -std::pow(x - 5, 2) + 8; };

  std::vector<float> data(10);

  for (std::size_t i = 0; i < 10; ++i)
    data[i] = f(static_cast<float>(i));

  for (std::size_t i = 1; i < 9; ++i) {
    auto res = pitchfinder::compute_extremum_of_polynomial_fit(data, i);
    EXPECT_NEAR(res.first, float{5}, 1e-4);
    EXPECT_NEAR(res.second, float{8}, 1e-4);
  }

  auto res = pitchfinder::compute_extremum_of_polynomial_fit(data, 0);
  EXPECT_NEAR(res.first, float{0}, 1e-4);
  EXPECT_NEAR(res.second, f(float{0}), 1e-4);

  res = pitchfinder::compute_extremum_of_polynomial_fit(data, data.size() - 1);
  EXPECT_NEAR(res.first, static_cast<float>(data.size() - 1), 1e-4);
  EXPECT_NEAR(res.second, f(static_cast<float>(data.size() - 1)), 1e-4);
}
