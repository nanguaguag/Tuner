#include <gtest/gtest.h>

#include "pitchfinder/autocorrelation.h"
#include "pitchfinder/r2fft.h"

#include <fstream>
#include <iomanip>
#include <ios>
#include <iostream>
#include <numbers>
#include <random>
#include <span>

namespace {
std::vector<float> autocorrelate_ref(std::span<const float> input) {
  std::vector<float> output(input.size(), 0);

  for (std::size_t i = 0; i < input.size(); ++i) {
    for (std::size_t j = i; j < input.size(); ++j) {
      output[i] += input[j - i] * input[j];
    }
    output[i] /= input.size();
  }

  auto f = 1 / output[0];
  for (auto &o : output) {
    o *= f;
  }
  return output;
}

void autocorrelate_check(std::span<const float> input) {
  std::size_t num_values = input.size();

  r2fft::RFFT<float> fft(2 * num_values, r2fft::Invariant::Amplitude);

  auto result_ref = autocorrelate_ref(input);
  std::vector<std::complex<float>> spectrum(num_values + 1);
  std::vector<float> result(2 * num_values);
  pitchfinder::autocorrelate(input, spectrum, result, fft);

  for (std::size_t i = 0; i < result_ref.size(); ++i) {
    // std::cout << std::fixed << std::setprecision(4) << result_ref[i] << " / "
    //           << std::fixed << std::setprecision(4) << result[i] <<
    //           std::endl;
    EXPECT_NEAR(result_ref[i], result[i], 1e-6);
  }
}

} // namespace

TEST(Autocorrelation, Const) {
  const std::size_t num_values = 32;
  std::vector<float> input(num_values, 1);

  autocorrelate_check(input);
}

TEST(Autocorrelation, Sine) {
  const std::size_t num_values = 32;
  std::vector<float> input(num_values);

  for (std::size_t i = 0; i < num_values; ++i) {
    input[i] = std::sin(2 * std::numbers::pi_v<float> * static_cast<float>(i) /
                        static_cast<float>(num_values));
  }

  autocorrelate_check(input);
}

TEST(Autocorrelation, WriteCosine) {
  const std::size_t num_values = 256;
  std::vector<float> input(num_values);
  float dt = 0.5;   // Ttot = 128
  float freq = 0.1; // T = 10

  for (std::size_t i = 0; i < num_values; ++i) {
    const auto t = i * dt;
    input[i] = std::cos(2 * std::numbers::pi_v<float> * freq * t);
  }

  r2fft::RFFT<float> fft(2 * num_values, r2fft::Invariant::Amplitude);
  std::vector<std::complex<float>> spectrum(num_values + 1);
  std::vector<float> result(2 * num_values);
  pitchfinder::autocorrelate(input, spectrum, result, fft);

  std::ofstream out("writecos.txt");
  for (std::size_t i = 0; i < num_values; ++i) {
    out << std::scientific << std::setprecision(8) << i * dt << " " << result[i]
        << std::endl;
  }
}

TEST(Autocorrelation, Random) {
  const std::size_t num_values = 32;
  std::vector<float> input(num_values);
  std::mt19937 gen(0);
  std::uniform_real_distribution<double> dist(-100.0, 100.0);

  for (std::size_t i = 0; i < num_values; ++i) {
    input[i] = dist(gen);
  }

  autocorrelate_check(input);
}

TEST(Autocorrelation, RandomLarge) {
  const std::size_t num_values = 1024;
  std::vector<float> input(num_values);
  std::mt19937 gen(0);
  std::uniform_real_distribution<double> dist(-100.0, 100.0);

  for (std::size_t i = 0; i < num_values; ++i) {
    input[i] = dist(gen);
  }

  autocorrelate_check(input);
}

TEST(Autocorrelation, CompensateLoss) {
  const std::size_t num_values = 32;
  std::vector<float> input(num_values, float{1});
  r2fft::RFFT<float> fft(2 * num_values, r2fft::Invariant::Amplitude);

  std::vector<std::complex<float>> spectrum(num_values + 1);
  std::vector<float> result(2 * num_values);

  pitchfinder::autocorrelate(input, spectrum, result, fft);

  std::ofstream out("autocorr_const.txt");
  for (std::size_t i = 0; i < num_values; ++i) {
    const auto compensated =
        pitchfinder::autocorrelation_compensate_loss(i, num_values, result[i]);
    EXPECT_NEAR(compensated, float{1}, 1e-5);
    out << std::scientific << std::setprecision(8) << i << " " << result[i]
        << " " << compensated << std::endl;
  }
}

TEST(Autocorrelation, PartialCompensateLoss) {
  const std::size_t num_values = 32;
  std::vector<float> input(num_values, float{1});
  r2fft::RFFT<float> fft(2 * num_values, r2fft::Invariant::Amplitude);

  std::vector<std::complex<float>> spectrum(num_values + 1);
  std::vector<float> result(2 * num_values);

  pitchfinder::autocorrelate(input, spectrum, result, fft);

  std::ofstream out("autocorr_const_partcomp.txt");
  for (std::size_t i = 0; i < num_values; ++i) {
    const auto none_compensated = pitchfinder::autocorrelation_compensate_loss(
        i, num_values, 0, result[i]);
    EXPECT_NEAR(none_compensated, result[i], 1e-6);

    const auto full_compensated = pitchfinder::autocorrelation_compensate_loss(
        i, num_values, 1, result[i]);
    EXPECT_NEAR(full_compensated, float{1}, 1e-5);

    const auto part_compensated = pitchfinder::autocorrelation_compensate_loss(
        i, num_values, static_cast<float>(0.5), result[i]);

    out << std::scientific << std::setprecision(8) << i << " " << result[i]
        << " " << full_compensated << " " << part_compensated << std::endl;
  }
}

// // DELETE THIS AGAIN
// TEST(Autocorrelation, WriteSineLarge) {
//   const std::size_t num_values = 1048;
//   std::vector<float> input(num_values);
//   float dt = 1 / 48000.0;   // Ttot = 128
//   float freq = 1000; // T = 10
//
//   for (std::size_t i = 0; i < num_values; ++i) {
//     const auto t = i * dt;
//     input[i] = std::sin(2 * std::numbers::pi_v<float> * freq * t);
//   }
//
//   r2fft::RFFT<float> fft(2 * num_values, r2fft::Invariant::Amplitude);
//   std::vector<std::complex<float>> spectrum(num_values + 1);
//   std::vector<float> result(2 * num_values);
//   pitchfinder::autocorrelate(input, spectrum, result, fft);
//
//   std::ofstream out("writecos.txt");
//   for (std::size_t i = 0; i < num_values; ++i) {
//     out << std::scientific << std::setprecision(8) << i * dt << " " <<
//     result[i]
//         << std::endl;
//   }
// }
