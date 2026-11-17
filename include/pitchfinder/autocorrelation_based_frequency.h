#ifndef PITCHFINDER_AUTOCORRELATION_BASED_FREQUENCY_H
#define PITCHFINDER_AUTOCORRELATION_BASED_FREQUENCY_H

#include <optional>
#include <span>

namespace pitchfinder {

struct AutocorrelationBasedPitchResult {
  float frequency{0};
  std::size_t peak_index{0};
  float peak_index_accurate{0};
  float peak_value_accurate{0};
};

/** Find pitch by evaluating autocorrelation.
 * In principle, the highest peak (apart from the one at 0) defines the
 * frequency.
 * @note Autocorrelation as computed by `autocorrelate` has a loss in amplitude
 * with increasing shifts, this favours peaks at higher frequencies (smaller
 * shifts). This behavior is favourable, since for perfect waves, this would
 * mean, that we easily could get the peaks at the lower frequency (shift at
 * multiple of the period duration). However, the the loss might be larger than
 * we actually want. To partially compensate this use the function
 * `find_autocorrelation_based_pitch(...)` with loss_compensation.
 * @param autocorrelation Autocorrelation as computed by `autocorrelate(...)`.
 * Make sure that you only pass here the relevant part (which is the first half
 * of the result in autocorrelate(...)`.
 * @param dt Time step between two samples.
 * @param frequency_min Minimum allowed frequency to detect.
 * @param frequency_max Maximum allowed frequency to detect.
 * @return Result with frequency, and time shift.
 */
std::optional<AutocorrelationBasedPitchResult>
find_autocorrelation_based_pitch(std::span<const float> autocorrelation,
                                 float dt, float frequency_min,
                                 float frequency_max);

/** Find pitch by evaluation autocorrelation applying loss compensation.
 * Compared to the variant without loss compensation, this allows to account
 * (partially) for the loss in the autocorrelation due to zero-padding.
 * @param autocorrelation Autocorrelation as computed by `autocorrelate(...)`.
 * Make sure that you only pass here the relevant part (which is the first half
 * of the result in autocorrelate(...)`.
 * @param loss_compensation Passing 0 means no loss compensation (gives
 * the same result as the method without this parameter., passing 1 means full
 * loss compensation. Note that full loss compensation will most probably lead
 * to unstable results, since we cannot clearly take shifts of multiple periods
 * apart. So normally you would pass a value considerable smaller than 1.
 * @param dt Time step between two samples.
 * @param frequency_min Minimum allowed frequency to detect.
 * @param frequency_max Maximum allowed frequency to detect.
 * @return Result with frequency, and time shift.
 */
std::optional<AutocorrelationBasedPitchResult>
find_autocorrelation_based_pitch(std::span<const float> autocorrelation,
                                 float loss_compensation, float dt,
                                 float frequency_min, float frequency_max);

/** Find autocorrelation based peak, similar to a previously found peak.
 * This applies only a local search for the closest maximum and uses this
 * if it is close enough. Advantage is a more stable search over time. If the
 * autocorrelation does not change too much, we stay at previously found
 * frequencies, even if the global maximum pops up elsewhere.
 * @param autocorrelation Autocorrelation as computed by `autocorrelate(...)`.
 * Make sure that you only pass here the relevant part (which is the first half
 * of the result in autocorrelate(...)`.
 * @param previous_frequency Frequency which was detected before based on
 *   autocorrelation_previous.
 * @param dt Time step between two samples.
 * @param frequency_min Minimum allowed frequency to detect.
 * @param frequency_max Maximum allowed frequency to detect.
 * @param maximum_relative_frequency_range A found frequency must be in the
 *  range
 * ```
 *     (1-maximum_relative_frequency_range) * previous_frequency
 *       <=
 *      frequency
 *       <=
 *     (1+maximum_relative_frequency_range) * previous_frequency
 * ```
 *  If it is not no result will be returned. Smaller values can make the search
 *  cheaper. Reasonable values are probably around 0.05-0.5.
 * @return Result with frequency, and time shift. Can return nullopt if no
 *  reasonable was found.
 */
std::optional<AutocorrelationBasedPitchResult>
find_similar_autocorrelation_based_pitch(
    std::span<const float> autocorrelation, float previous_frequency, float dt,
    float frequency_min, float frequency_max,
    float maximum_relative_frequency_change);

// /** Compute similarity between two autocorrelation results.
//  * @note In general this is called cosine similarity.
//  * @param autocorrelation1 First autocorrelation.
//  * @param autocorrelation2 Second autocorrelation.
//  * @return 0 if there is no similarity, 1 if both are the same, -1 if both are
//  *   opposite (e.g. sin(x), -sin(x)), or values in between.
//  */
// float autocorrelation_similarity(std::span<const float> autocorrelation1,
//                                  std::span<const float> autocorrelation2);
} // namespace pitchfinder
#endif
