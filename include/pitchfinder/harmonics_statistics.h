#ifndef PITCHFINDER_HARMONICS_STATISTICS_H
#define PITCHFINDER_HARMONICS_STATISTICS_H

#include "pitchfinder/harmonic.h"

#include <span>

namespace pitchfinder {

/** Find frequency based on harmonics.
 * @note For computing the resulting frequency we use A-weighting for the
 * different harmonics.
 */
struct HarmonicsStatistics {
  explicit HarmonicsStatistics(std::span<const Harmonic> harmonics,
                               std::span<const float> spectrum_squared);
  /** The result frequency. */
  float frequency;

  /** Standard deviation.
   * This is the deviation of the base frequencies of the different harmonics.
   */
  float stddev;
};

} // namespace pitchfinder

#endif
