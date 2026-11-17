#ifndef PITCHFINDER_HARMONIC_FINDER_H
#define PITCHFINDER_HARMONIC_FINDER_H

#include "pitchfinder/harmonic.h"
#include "pitchfinder/windowing.h"

#include <complex>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace pitchfinder {

/** Potential base frequency, when a (sub)harmonic is given.
 * The equation is as follows:
 *   if check_index < 0:
 *     f_base = f_harmonic / (1 - check_index)
 *   else:
 *     f_base = f_harmonic * (1 + check_index)
 *  which means
 *    ...
 *    idx = -2 -> f_b = f_h / 3
 *    idx = -1 -> f_b = f_h / 2
 *    idx = 0  -> f_b = f_h
 *    idx = 1  -> f_b = f_h * 2
 *    idx = 2  -> f_b = f_h * 3
 *    ...
 * @param harmonic_check_index The index to check.
 * @param harmonic_frequency.
 * @return Base frequency.
 */
float harmonic_check_index_to_fbase(float harmonic_frequency,
                                    int harmonic_check_index);

/** Compute harmonic check index.
 * @param harmonic_frequency Considered harmonic frequency.
 * @param base_frequency Considered base frequency.
 * @param Harmonic check index.
 */
int harmonic_check_index(float harmonic_frequency, float base_frequency);

/** Allowed range for harmonic checks. */
std::pair<int, int> harmonic_check_index_range(float harmonic_frequency,
                                               float base_frequency_min,
                                               float base_frequency_max);

/** Class for finding the different harmonic peaks within a spectrum. */
class HarmonicFinder {
public:
  /** Parameters for finding harmonics in a spectrum. */
  struct Paras {
    bool operator==(const Paras &) const = default;

    /** Tolerance which defines when a frequency is still considered a harmonic.
     * This is a dimensionless value relative to the base frequency.
     */
    float allowed_tolerance{0.12};

    /**  Limit for computing mean over indices.
     * This is used to avoid excessive large kernels for computing the mean at a
     * single index, which can make computations very expensive.
     * This is the radius in indices, however it can be a float.
     */
    float mean_radius_limit{5.7};

    /** Maximum gap between two harmonics.
     * E.g. if we search harmonics and start at harmonic 3, then we might fail
     * to find  harmonic 4 and 5, but then again find 6. So the gap is 2
     * (harmonic 4 and 5 are missing). If max_gap would be 2, it would be fine
     * to go on with 6, if max gap would be 0 or 1, we would stop the searching
     * at harmonic 3.
     */
    std::size_t max_gap{3};

    /** Minimum required peak-to-noise ratio for a peak to be a harmonic. */
    float required_peak_to_noise_ratio{3};

    /** Threshold that a local maximum is used as such.
     * If a spectrum value of a harmonic is below the harmonic where the search
     * was started, it will not treated as a valid harmonic. The parameter
     * defines the ratio. So e.g. 0.1 means the spectrum value harmonic must not
     * be smaller than 0.1 times the spectrum value of the  initial harmonic.
     */
    float required_relative_threshold{0.0001};

    /** Factor to check for a base frequency.
     * Given an initial frequency f_i, we check for variants of this range (end
     * included), with the following formula:
     *   if harmonic_check < 0:
     *      f_base = f_i / (1 - harmonic_check)
     *   else:
     *      f_base = f_i * (harmonic_check + 1)
     * Meaning e.g. (where hc means harmonic_check)
     *    ...
     *    hc = -2 -> f_i / 3
     *    hc = -1 -> f_i / 2
     *    hc =  0 -> f_i
     *    hc =  1 -> f_i * 2
     *    hc =  2 -> f_i * 3
     *    ...
     */
    std::array<int, 2> harmonic_check_range{-4, 4};

    /** Windowing function to use. */
    Window window_type{Window::Welch};
  };

  /** Reason why finding a single harmonic failed (or not). */
  enum class FailedReason {
    OutsideFrequencyRange,
    TooCloseToNeighboringHarmonic,
    NoLocalMaximum,
    BelowThreshold,
    PeakToNoiseRatioTooLow,
    Success
  };

  /** Harmonic with extra details, compared to the "normal" harmonics. */
  struct DetailedHarmonic {
    /** The harmonic number of the harmonic. */
    int harmonic_number;
    /** The frequency of the harmonic. */
    float frequency;
    /** Index in spectrum. */
    std::size_t spectrum_index;

    /** Predicted frequency. */
    float predicted_frequency;
    /** Minimum allowed frequency to be a harmonic. */
    float minimum_allowed_frequency;
    /** Maximum allowed frequency to be a harmonic. */
    float maximum_allowed_frequency;

    /** Actually used mean radius in indices. */
    float mean_radius;

    /** Peak to noise ratio. */
    float peak_to_noise_ratio;

    /** Reason, why finding harmonic failed. */
    FailedReason failed_reason;

    /** Return base frequency.
     * @note This assumes that here is no inharmonicity, so the result is simply
     *  frequency / harmonic_number.
     * @return base frequency.
     */
    [[nodiscard]] float base_frequency() const {
      return frequency / static_cast<float>(harmonic_number);
    }
  };

  /** Default constructor. */
  HarmonicFinder() = default;

  /** Constructor.
   * @param spectrum Spectrum of samples.
   * @param spectrum_squared Square of absolute values of each of the sample of
   * the spectrum.
   * @param spectrum_previous Spectrum of previous call (can be empty if not
   * available).
   * @param spectrum_time_shift Time shift between spectrum and
   * spectrum_previous.
   * @param df Frequency difference between two neighboring values in the
   * spectrum.
   * @param frequency_min Frequencies smaller than this value are not considered
   * as valid base frequency.
   * @param frequency_max Frequencies larger than this value are not considered
   * as valid base frequency.
   * @param paras Parameters controlling the search.
   */
  HarmonicFinder(std::span<const std::complex<float>> spectrum,
                 std::span<const float> spectrum_squared,
                 std::span<const std::complex<float>> spectrum_previous,
                 float spectrum_time_shift, float df, float frequency_min,
                 float frequency_max, const Paras &paras);

  /** Reset class with new spectra.
   * See description of constructor for the meaning of the different arguments.
   */
  void reset(std::span<const std::complex<float>> spectrum,
             std::span<const float> spectrum_squared,
             std::span<const std::complex<float>> spectrum_previous,
             float spectrum_time_shift, float df, float frequency_min,
             float frequency_max, const Paras &paras);

  /** Given a harmonic, find as much of the neighboring ones as possible.
   * @param starting_point Initial harmonic, where we start search. Note that
   * this will be added to the result vector as it is.
   * @param harmonics Here, the results are stored. Note that this vector will
   * *not* be cleared, but we will append the starting point and and further
   * found harmonics to this vector. the newly added harmonics, will be sorted
   * according to the harmonic number.
   */
  void complete_harmonics(const Harmonic &starting_point,
                          std::vector<Harmonic> &harmonics) const;

  /** Same as the other complete_harmonics(), but providing more output.
   * This outputs __all__ harmonics, even when no peaks were found and
   * also gives a reason, why they were not found.
   */
  void complete_harmonics(const DetailedHarmonic &starting_point,
                          std::vector<DetailedHarmonic> &harmonics) const;

  /** Find best matching harmonics.
   * @param frequency Frequency, for which to find harmonics, where the
   * frequency itself is not necessarily the base frequency, but the one of one
   * harmonic, or subharmonic. If this is 0, we will use the global maximum of
   * the spectrum as a starting point.
   * @param harmonics Here we will store the result. Will be cleared at the
   * beginning of the functions.
   * @param harmonic_check_range If not std::nullopt, this overrides the
   * harmonic_check_ranges from the input parameters.
   */
  void find_best_matching_harmonics(
      float frequency, std::vector<Harmonic> &harmonics,
      const std::optional<std::array<int, 2>> harmonic_check_range) const;

  /** Find a good initial harmonic to start the search for further harmonics.
   * @param base_frequency Base frequency.
   * @return Harmonic where we can start the search for further harmonics.
   */
  [[nodiscard]] std::optional<Harmonic>
  find_initial_harmonic(float base_frequency) const;

  [[nodiscard]] std::optional<DetailedHarmonic>
  find_initial_harmonic_detailed(float base_frequency) const;

  /** This computes a rating for the given harmonics.
   * This tries to describe a dependency in which the higher the rating, the
   * more probable it is that the underlying base frequency is the true one.
   * @param harmonics Harmonics.
   * @return Rating value.
   */
  [[nodiscard]] float compute_rating(std::span<const Harmonic> harmonics) const;

  /** Same as the other compute_rating(), but takes the DetailedHarmonics. */
  [[nodiscard]] float
  compute_rating(std::span<const DetailedHarmonic> harmonics) const;

  /** Return frequency at global maximum.
   * This is e.g. used for getting a hint of the base frequency.
   */
  [[nodiscard]] float global_maximum_frequency() const;

protected:
  template <typename H>
  std::optional<H> find_initial_harmonic_impl(float base_frequency) const;

  /** Actual implementation of completing harmonics.
   * @tparam H Can be `Harmonic` or `DetailedHarmonic`.
   */
  template <typename H>
  void complete_harmonics_impl(const H &initial_harmonic,
                               std::vector<H> &harmonics) const;

  /** Return frequency at a given spectrum index.
   * This will not simply return df * index, but a more accurate frequency based
   * on the two spectra, provided to the constructor.
   * @param index Index in spectrum.
   * @return Accurate frequency.
   */
  [[nodiscard]] float frequency(std::size_t index) const;

  /** Find global maximum index.
   * This just searches within the allowed frequency range (frequency_min to
   * frequency_max), and also makes sure that the peaks are not at the
   * boundaries.
   * @return Index at global maximum.
   */
  [[nodiscard]] std::size_t find_global_maximum_index() const;

  /** Check if the value at the given index is a local maximum.
   * @param index Index to check.
   * @param fmin Smallest allowed frequency to be considered maximum.
   * @param fmax Largest allowed frequency to be considered maximum.
   * @return Accurate frequency if value is a local maximum, 0 if it is no local
   * maximum.
   */
  [[nodiscard]] float check_local_maximum(std::size_t index, float fmin,
                                          float fmax) const;

  /** Find a local maximum within a given search radius.
   * @param center_index Center index where defining the center of the search
   * region. This is a float, so it does not have to start exactly at a specific
   * element in the spectra, but it can be anywhere between two indices.
   * @param search_radius The local maximum is search in the range
   *    [center_index - search-radius -- center_index + search_radius].
   * @return Pair with index of local maximum as well as the accurate frequency
   * at this position. If no local maximum is found this will return 0 for both
   * values.
   */
  [[nodiscard]] std::pair<std::size_t, float>
  find_local_maximum(float center_index, float search_radius) const;

  /** Check how much the value at a specific spectrum index stands out.
   * This is defined as follows
   *   Noise is the average of the values in the range
   *      [index - mean_radius -- index + mean_radius] (begin and end included),
   *   but the one or two values at center index are excluded. One value is used
   * for odd number of values, two values for even number of values. The peak
   * value which is used is either the center index (in case of odd number of
   * values) or the higher one of the two center indices (in case of even number
   * of values).
   * @param peak_index_float Spectrum index of the peak. Since we can have
   *   increased accuracy, this ia float value, which can also be in-between of
   *   indices.
   * @param mean_radius This defines the extent over which the noise level
   *   is computed [index - mean_radius -- index + mean_radius]. Similar to
   *   peak_index_float, this is float, but we the actual indices we use
   *   ceil/floor to round the indices within the rate.
   * @return Peak to noise ratio.
   */
  [[nodiscard]] float peak_to_noise_ratio(float peak_index_float,
                                          float mean_radius) const;

  /** This computes a rating for the given harmonics.
   * This tries to describe a dependency in which the higher the rating, the
   * more probable it is that the underlying base frequency is the true one.
   * @tparam H This can be `Harmonic` or `DetailedHarmonic`
   * @param harmonics Harmonics.
   * @return Rating value.
   */
  template <typename H>
  float compute_rating_impl(std::span<const H> harmonics) const;

  /** Spectrum squared (std::norm(spectrum[i]). */
  std::span<const float> spectrum_squared;
  /** Spectrum. */
  std::span<const std::complex<float>> spectrum;
  /** Which was computed for a chunk before the `spectrum`.
   * Can be empty if no previous spectrum exists. Required for computing more
   * accurate frequencies.
   */
  std::span<const std::complex<float>> spectrum_previous;
  /** How many seconds the samples of `spectrum` are behind `spectrum_previous`.
   */
  float spectrum_time_shift{0};
  /** Frequency step of spectrum and spectrum_previous. */
  float df{0};
  /** Minimum allowed frequency to detect. */
  float frequency_min{0};
  /** Maximum allowed frequency to detect. */
  float frequency_max{0};

  /** Parameter controlling the search. */
  Paras paras;

  /** Index at global maximum. */
  std::size_t global_maximum_index{0};

  /** Accurate frequency at global maximum */
  float _global_maximum_frequency{0};
};

} // namespace pitchfinder

#endif
