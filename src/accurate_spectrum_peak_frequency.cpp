#include "pitchfinder/accurate_spectrum_peak_frequency.h"
#include "pitchfinder/logging.h"

#include <cmath>
#include <complex>
#include <iostream>
#include <numbers>

namespace pitchfinder {

namespace {
constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto pi2 = 2 * std::numbers::pi_v<float>;
constexpr auto pi2inv = float{1} / pi2;
} // namespace

float accurate_spectrum_peak_frequency(
    std::size_t spectrum_peak_index,
    std::span<const std::complex<float>> spectrum1,
    std::span<const std::complex<float>> spectrum2, const float df,
    const float time_shift_between_spectra) {
  const auto freq_low_accuracy = static_cast<float>(spectrum_peak_index) * df;
  if (spectrum_peak_index == 0 || spectrum1.empty() || spectrum2.empty() ||
      time_shift_between_spectra == 0)
    return freq_low_accuracy;

  const auto phase1 = std::arg(spectrum1[spectrum_peak_index]);
  const auto phase2 = std::arg(spectrum2[spectrum_peak_index]);
  const auto dphase = phase2 - phase1;
  const auto num_waves = std::round(
      time_shift_between_spectra * freq_low_accuracy - pi2inv * dphase);
  // std::cout << ((num_waves + pi2inv * dphase) / time_shift_between_spectra) /
  //                      df -
  //                  spectrum_peak_index
  //           << std::endl;
  const auto freq_high_accuracy =
      (num_waves + pi2inv * dphase) / time_shift_between_spectra;
  // std::cout << "  I = " << spectrum_peak_index << ", f=" <<
  // freq_high_accuracy
  //           << ", ih=" << freq_high_accuracy / df << " dphase=" << dphase
  //           << ", s1 = " << spectrum1[spectrum_peak_index]
  //           << ", s2 = " << spectrum2[spectrum_peak_index] << " df=" << df
  //           << ", delta t=" << time_shift_between_spectra
  //           << ", num_waves = " << num_waves << std::endl;
  const auto idx_high_accuracy = freq_high_accuracy / df;

  // LOGV("freqs: %f <=> %f, nw=%f, pi2inv=%f, dph=%f, dt=%f ",
  // freq_low_accuracy,
  //      freq_high_accuracy, num_waves, pi2inv, dphase,
  //      time_shift_between_spectra);

  // if the correction is so big, that the fft would peak at another frequency
  //  fall back to low accuracy
  // I would assume an index error greater than 0.5 would peak at another index,
  //  but in practice this seems not to be true. Tests showed, that one could
  //  get and error of ~0.51, so we use a bit larger allowed value of 0.6 here
  //  for the check
  if (std::abs(static_cast<float>(idx_high_accuracy) -
               static_cast<float>(spectrum_peak_index)) > 0.6) {
    return freq_low_accuracy;
  }

  return freq_high_accuracy;
}

} // namespace pitchfinder
