#ifndef PITCHFINDER_ACCURATE_SPECTRUM_PEAK_FREQUENCY_H
#define PITCHFINDER_ACCURATE_SPECTRUM_PEAK_FREQUENCY_H

#include <complex>
#include <span>

namespace pitchfinder {

/** Computing the accurate frequency at a peak of a spectrum index.
 * @param spectrum_peak_index Index in the spectra, for which the accurate
 * frequency is needed.
 * @param spectrum1 First spectrum. Can be empty if spectrum2 is not empty.
 * @param spectrum2 Second spectrum. Can be empty if spectrum1 is not empty.
 *   Note that otherwise the second spectrum must have the same size as
 * spectrum1 and it must be based on a time signal which comes slightly later.
 * @param time_shift_between_spectra: Time shift between spectrum1 and
 * spectrum2, i.e. "start time spectrum 2" - "start time spectrum 1".  Only
 * required if spectrum1 and spectrum2 are not null. You can disable the
 * high-accuracy mode also by providing 0 here (then we use f = df * index).
 * @return Accurate frequency.
 */
float accurate_spectrum_peak_frequency(
    std::size_t spectrum_peak_index,
    std::span<const std::complex<float>> spectrum1,
    std::span<const std::complex<float>> spectrum2, float df,
    float time_shift_between_spectra);
} // namespace pitchfinder

#endif
