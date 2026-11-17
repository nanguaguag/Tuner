#ifndef PITCHFINDER_HARMONICS_ENERGY_H
#define PITCHFINDER_HARMONICS_ENERGY_H

#include "pitchfinder/harmonic.h"

#include <span>

namespace pitchfinder {

/** Energy measures of harmonics in a signal. */
struct HarmonicsEnergy {
  /** Default constructor. */
  HarmonicsEnergy() = default;
  /** Constructor.
   * @param harmonics List of harmonics in signal.
   * @param spectrum_squared Underlying spectrum, in which the harmonics were
   *   found. This is the squared spectrum, which is
   *     `spectrum_squared[i] = spectrum[i] * conj(spectrum[i])`
   */
  HarmonicsEnergy(std::span<const Harmonic> harmonics,
                  std::span<const float> spectrum_squared);
  /** Absolute energy of harmonics.
   * We add the values of spectrum_squared at the harmonic indices + value to
   * the left and right to obtain this value.
   */
  float absolute{0};
  /** Relative energy of harmonics compared to total signal energy.
   * This is `absolute / sum(spectrum_squared)`.
   */
  float relative{0};
};

} // namespace pitchfinder

#endif
