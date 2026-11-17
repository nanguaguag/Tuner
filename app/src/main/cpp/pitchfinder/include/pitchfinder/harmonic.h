#ifndef PITCHFINDER_HARMONIC_H
#define PITCHFINDER_HARMONIC_H

#include <cstddef>

namespace pitchfinder {

/** Class representing a single harmonic. */
class Harmonic {
public:
  /** The harmonic number of the harmonic. */
  int harmonic_number;
  /** The frequency of the harmonic. */
  float frequency;
  /** Index in spectrum. */
  std::size_t spectrum_index;

  // /** The spectrum amplitude of the harmonic.
  //  * Note that this is not necessarily the spectrum value at a specific
  //  index,
  //  * but can e.g. be a suitable fit between two bins.
  //  */
  // float spectrum_amplitude_squared;

  /** Return base frequency.
   * @note This assumes that here is no inharmonicity, so the result is simply
   *  frequency / harmonic_number.
   * @return base frequency.
   */
  [[nodiscard]] float base_frequency() const {
    return frequency / static_cast<float>(harmonic_number);
  }
};

} // namespace pitchfinder

#endif
