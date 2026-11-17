#ifndef PITCHFINDER_AUTOCORRELATION_H
#define PITCHFINDER_AUTOCORRELATION_H

#include "pitchfinder/r2fft.h"

#include <complex>
#include <span>

namespace pitchfinder {

/** Compute autocorrelation of signal.
 * @param input Signal. Must be power of 2.
 * @param spectrum Signal spectrum. Since we are zero-padding the input signal
 * to get a non-periodic autocorrelation, the size must be "input.size() + 1".
 * After calling the function, this will contain the frequency spectrum.
 * @param autocorrelation Here the autocorrelation will be stored. Must have
 * size 2 * input.size(), since this is required internally. Relevant are only
 * the first input.size() entries.
 * @param fft FFT class with size 2 * input.size() and invariant amplitude:
 *   r2fft::RFFT<float> fft(2 * input.size(), r2fft::Invariant::Amplitude);
 */
void autocorrelate(std::span<const float> input,
                   std::span<std::complex<float>> spectrum,
                   std::span<float> autocorrelation,
                   const r2fft::RFFT<float> &fft);

/** Compensate the drop-off of the autocorrelation due to zero-padding.
 * To avoid periodic effects, before computing the autocorrelation, the input
 * signal must be zero-padded. However, this will lead to a drop-off with higher
 * shifts. This e.g. means that when you compute the autocorrelation of a
 * sine-signal the autocorrelation amplitude is tending to zero for high shifts.
 * This function does compensate for this loss, such that e.g. the
 * autocorrelation of a sine wave again becomes a sine wave with constant
 * amplitude.
 * @param index Index in autocorrelation array.
 * @param num_input Length of original signal (before zero-padding).
 * @param value Autocorrelation value at given `index`.
 * @return Compensated value.
 */
float autocorrelation_compensate_loss(std::size_t index, std::size_t num_input,
                                      float value);

/** Partial compensation of drop-off.
 * Similar than the one above, but with parameter which controls the amount
 * of compensation.
 * @param index Index in autocorrelation array.
 * @param num_input Length of original signal (before zero-padding).
 * @param compensation 0 for no compensation, 1 for full compensation.
 * @param value Autocorrelation value at given `index`.
 * @return Compensated value.
 */
float autocorrelation_compensate_loss(std::size_t index, std::size_t num_input,
                                      float compensation, float value);

} // namespace pitchfinder

#endif
