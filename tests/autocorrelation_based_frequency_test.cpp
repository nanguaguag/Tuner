#include <algorithm>
#include <gtest/gtest.h>

#include "pitchfinder/autocorrelation_based_frequency.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <ios>
#include <numbers>

TEST(CorrBasedFreq, CosLowSlope) {
  std::vector<float> values(200);

  float dt = 0.406;          // total time = 81.2
  float autocorr_freq = 0.2; // T = 5
  float amplitude = 10;

  float frequency_min = 0.001;
  float frequency_max = 1 / (2 * dt);

  float slope = -0.01; // 81.2 * 0.1 = 0.812

  std::ofstream testout("corr_based_freq_lowslo_test.txt");

  for (std::size_t i = 0; i < values.size(); ++i) {
    const auto t = i * dt;
    const auto amplitude_sloped = amplitude + t * slope;
    values[i] = amplitude_sloped *
                std::cos(2 * std::numbers::pi_v<float> * autocorr_freq * t);
    testout << std::scientific << std::setprecision(8) << t << " " << values[i]
            << std::endl;
  }

  auto result = pitchfinder::find_autocorrelation_based_pitch(
      values, dt, frequency_min, frequency_max);

  EXPECT_TRUE(result.has_value());
  // EXPECT_EQ(dt * result->peak_index, 1.0 / autocorr_freq);
  EXPECT_NEAR(dt * result->peak_index_accurate, 1.0 / autocorr_freq, 7e-3);
  // EXPECT_NEAR(result->frequency, autocorr_freq, 1e-4);
}

TEST(CorrBasedFreq, CosRealistic) {
  std::vector<float> values(200);

  float dt = 0.406;          // total time = 81.2
  float autocorr_freq = 0.2; // T = 5
  float amplitude = 10;

  float frequency_min = 0.001;
  float frequency_max = 1 / (2 * dt);

  float slope = -amplitude / (values.size() * dt);

  std::ofstream testout("corr_based_freq_test.txt");

  for (std::size_t i = 0; i < values.size(); ++i) {
    const auto t = i * dt;
    const auto amplitude_sloped = amplitude + t * slope;
    values[i] = amplitude_sloped *
                std::cos(2 * std::numbers::pi_v<float> * autocorr_freq * t);
    testout << std::scientific << std::setprecision(8) << t << " " << values[i]
            << std::endl;
  }

  auto result = pitchfinder::find_autocorrelation_based_pitch(
      values, dt, frequency_min, frequency_max);

  EXPECT_TRUE(result.has_value());
  // EXPECT_EQ(dt * result->peak_index, 1.0 / autocorr_freq);
  EXPECT_NEAR(dt * result->peak_index_accurate, 1.0 / autocorr_freq, 3e-3);
  // EXPECT_NEAR(result->frequency, autocorr_freq, 1e-4);
}

TEST(CorrBasedFreq, LossCompensation) {
  std::vector<float> values(200);
  // max_freq = 10, min_freq = 1/(200*0.1)=1/20 = 0.05
  float dt = 0.1;
  // float fmax = float{1} / dt;
  float fmin = float{1} / (dt * static_cast<float>(values.size()));
  float loss = 0.5;
  for (std::size_t i = 0; i < values.size(); ++i) {
    values[i] = 1 - static_cast<float>(i) / static_cast<float>(values.size());
  }

  // create a minimum, since the detector does not start searching before this
  values[1] = 0;

  // create a very slight maximum, freq = 1/(dt*maximum_index)=1/(0.1*104) =
  // 0.0961
  std::size_t maximum_index = 104;
  values[maximum_index] += 1e-3;

  std::ofstream testout("corr_based_freq_loss_comp.txt");
  for (std::size_t i = 0; i < values.size(); ++i) {
    testout << std::scientific << std::setprecision(8) << dt * i << " "
            << values[i] << std::endl;
  }

  float fmax = float{1} / (4 * dt);
  // std::cout << "fmin=" << fmin << ", fmax=" << fmax
  //           << ", fpeak=" << float{1} / (maximum_index * dt) << std::endl;
  auto result =
      pitchfinder::find_autocorrelation_based_pitch(values, dt, fmin, fmax);
  // without slope correction, we do not find the peak
  EXPECT_FALSE(result);
  // std::cout << result.has_value() << " max_ind=" << result->peak_index
  //           << ", max_ind_acc=" << result->peak_index_accurate
  //           << " f=" << result->frequency << std::endl;
  result = pitchfinder::find_autocorrelation_based_pitch(values, float{1}, dt,
                                                         fmin, fmax);
  // with slope correction, we find the peak
  EXPECT_EQ(result->peak_index, maximum_index);
  // std::cout << result.has_value() << " max_ind=" << result->peak_index
  //           << ", max_ind_acc=" << result->peak_index_accurate
  //           << " f=" << result->frequency << std::endl;

  // small slope correction does not find the peak (adjusted by trial and
  // error)
  result = pitchfinder::find_autocorrelation_based_pitch(values, float{0.2}, dt,
                                                         fmin, fmax);
  // with slope correction, we find the peak
  EXPECT_NE(result->peak_index, maximum_index);

  // ... larger correction helps again
  result = pitchfinder::find_autocorrelation_based_pitch(values, float{0.8}, dt,
                                                         fmin, fmax);
  // with slope correction, we find the peak
  EXPECT_EQ(result->peak_index, maximum_index);
}

// TEST(CorrBasedFreq, Similarity) {
//   std::size_t num_values = 128;
//   std::vector<float> s1(num_values);
//   std::vector<float> s2(num_values);
//   float freq = 5;
//   float a1{4};
//   float a2{8};
//
//   for (std::size_t i = 0; i < num_values; ++i) {
//     s1[i] =
//         a1 * std::sin(2 * std::numbers::pi_v<float> * static_cast<float>(i) /
//                       static_cast<float>(num_values) * freq);
//     s2[i] =
//         a2 * std::sin(2 * std::numbers::pi_v<float> * static_cast<float>(i) /
//                       static_cast<float>(num_values) * freq);
//   }
//   auto similarity = pitchfinder::autocorrelation_similarity(s1, s2);
//   EXPECT_NEAR(similarity, float{1}, 1e-6);
//
//   for (std::size_t i = 0; i < num_values; ++i) {
//     s2[i] =
//         -a2 * std::sin(2 * std::numbers::pi_v<float> * static_cast<float>(i)
//         /
//                        static_cast<float>(num_values) * freq);
//   }
//   similarity = pitchfinder::autocorrelation_similarity(s1, s2);
//   EXPECT_NEAR(similarity, -float{1}, 1e-6);
// }

TEST(CorrBasedFreq, SimilarPitch) {
  std::vector<float> values(200);
  float dt = 0.25;
  float autocorr_freq = float{1} / (float{32} * dt);

  const float frequency_min =
      float{1} / (static_cast<float>(values.size() * dt));
  const auto frequency_max = std::numeric_limits<float>::max();

  std::ofstream testout("corr_based_freq_similar_test.txt");
  for (std::size_t i = 0; i < values.size(); ++i) {
    const auto t = i * dt;
    const auto loss = static_cast<float>(values.size() - i) /
                      static_cast<float>(values.size());
    values[i] =
        loss * std::cos(2 * std::numbers::pi_v<float> * autocorr_freq * t);

    testout << std::scientific << std::setprecision(8) << t << " " << values[i]
            << std::endl;
  }

  // check 1: freq is already correct
  // expected frequency at 2 * 32 = 64
  float freq_prev = float{1} / (float{64} * dt);
  auto r = pitchfinder::find_similar_autocorrelation_based_pitch(
      values, freq_prev, dt, frequency_min, frequency_max, 1.0);
  EXPECT_TRUE(r.has_value());
  EXPECT_NEAR(r->frequency, float{1} / (float{64} * dt),
              float{1e-4} * frequency_min);
  EXPECT_EQ(r->peak_index, std::size_t{64});

  // check 2: freq is too low
  // expected frequency at 2 * 32 = 64
  freq_prev = float{1} / (float{58} * dt);
  r = pitchfinder::find_similar_autocorrelation_based_pitch(
      values, freq_prev, dt, frequency_min, frequency_max, 1.0);
  EXPECT_TRUE(r.has_value());
  EXPECT_NEAR(r->frequency, float{1} / (float{64} * dt),
              float{1e-4} * frequency_min);
  EXPECT_EQ(r->peak_index, std::size_t{64});

  // check 3: freq is too high
  // expected frequency at 2 * 32 = 64
  freq_prev = float{1} / (float{70} * dt);
  r = pitchfinder::find_similar_autocorrelation_based_pitch(
      values, freq_prev, dt, frequency_min, frequency_max, 1.0);
  EXPECT_TRUE(r.has_value());
  EXPECT_NEAR(r->frequency, float{1} / (float{64} * dt),
              float{1e-4} * frequency_min);
  EXPECT_EQ(r->peak_index, std::size_t{64});

  // check 4: we can also find other peaks, not only at index 64
  // expected frequency at 3 * 32 = 96
  freq_prev = float{1} / (float{100} * dt);
  r = pitchfinder::find_similar_autocorrelation_based_pitch(
      values, freq_prev, dt, frequency_min, frequency_max, 1.0);
  EXPECT_TRUE(r.has_value());
  EXPECT_NEAR(r->frequency, float{1} / (float{96} * dt),
              float{1e-4} * frequency_min);
  EXPECT_EQ(r->peak_index, std::size_t{96});

  // check 7: previous frequency too far away
  freq_prev = float{1} / (float{80} * dt);
  r = pitchfinder::find_similar_autocorrelation_based_pitch(
      values, freq_prev, dt, frequency_min, frequency_max, 0.05);
  EXPECT_FALSE(r.has_value());
}
