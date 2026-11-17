#include <gtest/gtest.h>

#include "pitchfinder/accurate_spectrum_peak_frequency.h"
#include "pitchfinder/r2fft.h"

#include <cmath>
#include <numbers>

namespace {
constexpr auto pi = std::numbers::pi_v<float>;

void test_accuracy(std::size_t num_samples, float frequency_index_float,
                   float relative_shift) {
  const float time_series_duration{3};
  const auto frequency_index =
      static_cast<std::size_t>(std::round(frequency_index_float));
  const auto frequency = frequency_index_float / time_series_duration;
  const auto time_shift = relative_shift * time_series_duration;
  const auto func = [=](float x) { return std::sin(2 * pi * frequency * x); };

  const auto df = float{1} / time_series_duration;
  const auto dt = time_series_duration / static_cast<float>(num_samples);
  std::vector<float> time_values1(num_samples); //   { it * dt }
  std::vector<float> values1(num_samples);      //   {func(timeValues1[it])}

  std::vector<float> time_values2(num_samples); // {timeValues1[it] + timeShift}
  std::vector<float> values2(num_samples);      // {func(timeValues2[it])}

  r2fft::RFFT<float> fft(num_samples, r2fft::Invariant::Amplitude);

  for (std::size_t i = 0; i < num_samples; ++i) {
    const auto time1 = static_cast<float>(i) * dt;
    time_values1[i] = time1;
    values1[i] = func(time1);

    const auto time2 = time1 + time_shift;
    time_values2[i] = time2;
    values2[i] = func(time2);
  }

  std::vector<std::complex<float>> spectrum1(num_samples / 2 + 1);
  std::vector<std::complex<float>> spectrum2(num_samples / 2 + 1);

  fft.fft(values1, spectrum1);
  fft.fft(values2, spectrum2);

  const auto frequency_high_accuracy =
      pitchfinder::accurate_spectrum_peak_frequency(frequency_index, spectrum1,
                                                    spectrum2, df, time_shift);

  const auto error_low_accuracy =
      std::abs(frequency - frequency_index * df) / frequency * 100;
  const auto error_high_accuracy =
      std::abs(frequency - frequency_high_accuracy) / frequency * 100;
#if 0
  std::cout << "Target = " << std::fixed << std::setprecision(3) << frequency
            << " Hz, shift = " << relative_shift
            << ", f_low_acc = " << frequency_index * df
            << " Hz, f_high_acc = " << frequency_high_accuracy
            << ", err_low_acc = " << error_low_accuracy
            << "%, err_high_acc = " << error_high_accuracy << "%" << std::endl;
#endif
  if (error_low_accuracy < 1e-6)
    EXPECT_LE(error_high_accuracy, 1e-6);
  else
    EXPECT_LE(error_high_accuracy, error_low_accuracy);
  EXPECT_LE(error_high_accuracy, float{1});
}

} // namespace

TEST(AccurateSpectrumPeakFreq, FreqVariations) {
  const std::size_t num_samples{64};
  const float relative_shift{0.4};

  float freq_index_float{5};
  while (freq_index_float < 30) {
    freq_index_float += float{0.1};
    test_accuracy(num_samples, freq_index_float, relative_shift);
  }
}

TEST(AccurateSpectrumPeakFreq, ShiftVariations) {
  const std::size_t num_samples{64};
  const float freq_index_float{7.3};

  float relative_shift{0.1};

  while (relative_shift < 0.8) {
    relative_shift += float{0.05};
    test_accuracy(num_samples, freq_index_float, relative_shift);
  }
}
