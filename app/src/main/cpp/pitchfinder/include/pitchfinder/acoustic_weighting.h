#ifndef PITCHFINDER_ACOUSTIC_WEIGHTING_H
#define PITCHFINDER_ACOUSTIC_WEIGHTING_H

namespace pitchfinder {

/** Apply A-weighting to an acoustic amplitude value.
 * To get the delta-SPL, you would have to compute 20 * log10(result).
 * Info: At frequency=1000 Hz, the value will stay as it is.
 * @param amplitude Amplitude value to be A-weighted.
 * @param frequency Frequency in Hz where to apply A-weighting.
 * @return Scaled amplitude value according to A-weighting.
 */
float apply_a_weighting_to_amplitude(float amplitude, float frequency);

} // namespace pitchfinder

#endif
