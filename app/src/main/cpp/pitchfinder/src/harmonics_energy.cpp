#include "pitchfinder/harmonics_energy.h"
#include <algorithm>
#include <numeric>

namespace pitchfinder {

HarmonicsEnergy::HarmonicsEnergy(std::span<const Harmonic> harmonics,
                                 std::span<const float> spectrum_squared) {
  auto sum = std::accumulate(spectrum_squared.begin(), spectrum_squared.end(),
                             float{0});
  float hsum{0};

  if (sum > 0) {
    for (auto &h : harmonics) {
      const auto ibegin = std::max(h.spectrum_index, std::size_t{1}) - 1;
      const auto iend = std::min(h.spectrum_index + 2, spectrum_squared.size());
      for (std::size_t i = ibegin; i < iend; ++i)
        hsum += spectrum_squared[i];
    }
    absolute = hsum;
    relative = hsum / sum;
  } else {
    absolute = 0;
    relative = 0;
  }
}

} // namespace pitchfinder
