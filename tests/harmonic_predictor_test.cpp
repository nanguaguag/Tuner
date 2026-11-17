#include <gtest/gtest.h>

#include "pitchfinder/harmonic_predictor.h"

#include <fstream>
#include <iomanip>
#include <ios>
#include <random>

TEST(HarmonicPredictor, Linear) {
  auto f = [](int h) { return float{64} * h; };

  pitchfinder::HarmonicPredictor predictor;

  EXPECT_EQ(predictor.predict(6), float{0});

  predictor.add(3, f(3));
  for (std::size_t i = 0; i < 20; ++i) {
    EXPECT_NEAR(predictor.predict(i), f(i), 1e-12);
  }

  predictor.add(8, f(8));
  for (std::size_t i = 0; i < 20; ++i) {
    EXPECT_NEAR(predictor.predict(i), f(i), 1e-12);
  }

  predictor.add(43, f(43));
  for (std::size_t i = 0; i < 20; ++i) {
    EXPECT_NEAR(predictor.predict(i), f(i), 1e-12);
  }
}

TEST(HarmonicPredictor, PurelySquare) {
  // purely square function do not make sense for harmonics, but we don't
  // want that this fails.
  auto f = [](int h) { return float{16} * static_cast<float>(h * h); };

  pitchfinder::HarmonicPredictor predictor;

  predictor.add(3, f(3));
  predictor.add(6, f(6));

  EXPECT_NEAR(predictor.predict(4), float{0}, 1e-12);
}

TEST(HarmonicPredictor, Square) {
  auto f = [](int h) {
    return float{64} * h + float{16} * static_cast<float>(h * h);
  };

  pitchfinder::HarmonicPredictor predictor;

  EXPECT_EQ(predictor.predict(6), float{0});

  predictor.add(3, f(3));

  // after adding one value, we expect linear behavior
  for (std::size_t i = 0; i < 20; ++i) {
    const auto flin = f(3) * static_cast<float>(i) / static_cast<float>(3);
    EXPECT_NEAR(predictor.predict(i), flin, 1e-12);
  }

  predictor.add(5, f(5));
  // after adding two or more values, we expect perfect match
  for (std::size_t i = 0; i < 20; ++i) {
    EXPECT_NEAR(predictor.predict(i), f(i), 1e-12);
  }

  predictor.add(21, f(21));
  // after adding two values, we expect perfect match
  for (std::size_t i = 0; i < 20; ++i) {
    EXPECT_NEAR(predictor.predict(i), f(i), 1e-12);
  }
}

TEST(HarmonicPredictor, Regression) {
  auto f = [](int h) {
    return float{256} * h + float{2} * static_cast<float>(h * h);
  };

  std::mt19937 gen(0);
  std::uniform_int_distribution<int> dist_i(1, 20);
  std::uniform_real_distribution<float> dist_f(-0.1, 0.1);

  float num_samples = 1000;

  pitchfinder::HarmonicPredictor predictor;

  std::ofstream out("harmonic_predictor_samples.txt");

  for (std::size_t i = 0; i < num_samples; ++i) {
    const auto h = dist_i(gen);
    const auto fv = f(h);
    const auto fv_disturbed = (1 + dist_f(gen)) * fv;
    predictor.add(h, fv_disturbed);
    out << h << " " << std::scientific << std::setprecision(8) << fv_disturbed
        << std::endl;
  }

  std::ofstream out2("harmonic_predictor_regr.txt");
  for (std::size_t h = 0; h < 23; ++h) {
    const auto fv = predictor.predict(h);
    // input error was 10%, now we expect 1%. However, not with increasing
    // number of samples, the error does not go down to 0, since we disturb
    // linearly around the values, meaning that due to squaring values,
    // the higher values will be rated stronger.
    EXPECT_NEAR(fv, f(h), f(h) * 1e-2);
    out2 << h << " " << std::scientific << std::setprecision(8) << fv
         << std::endl;
  }
}
