#include "pitchfinder/harmonics_statistics.h"
#include "pitchfinder/acoustic_weighting.h"
#include "pitchfinder/updatable_statistics.h"

#include <cmath>

namespace pitchfinder {

HarmonicsStatistics::HarmonicsStatistics(
    std::span<const Harmonic> harmonics,
    std::span<const float> spectrum_squared) {
  UpdatableStatistics stat;
  for (const auto &h : harmonics) {
    const auto amp = std::sqrt(spectrum_squared[h.spectrum_index]);
    const auto weight = apply_a_weighting_to_amplitude(amp, h.frequency);
    const auto freq_base = h.base_frequency();
    stat.update(freq_base, weight);
  }

  frequency = stat.mean();
  stddev = stat.stddev();
}

} // namespace pitchfinder
