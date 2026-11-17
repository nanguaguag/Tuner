#ifndef PITCHFINDER_PITCH_FINDER_H
#define PITCHFINDER_PITCH_FINDER_H

#include "pitchfinder/autocorrelation_based_frequency.h"
#include "pitchfinder/harmonic.h"
#include "pitchfinder/harmonic_finder.h"
#include "pitchfinder/harmonics_energy.h"
#include "pitchfinder/r2fft.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <span>

namespace pitchfinder {

/** Pitch finding results based on spectrum peaks. */
struct HarmonicsBasedPitchResult {
  /** The harmonics, which fit spectrum peaks. */
  std::vector<Harmonic> harmonics;
  /** The resulting frequency. */
  float frequency{0};
  /** Frequency as proposed, when starting the harmonics search. */
  float firstly_proposed_frequency{0};
  /** Energy measures of harmonics. */
  HarmonicsEnergy energy;
  /** Reset all values. */
  void clear();
};

/** Parameters for enhancing detection based on the detection history.
 * A `sequence` is a sequence of similar samples, which are assumed to be from
 * the same recording. By using previously detected frequency as hint,
 * this can improve stability of always finding similar frequencies and not
 * being off by harmonics. Of course, this is at the risk of locking in at the
 * wrong frequency, but hopefully by adjusting different parameters in a good
 * way keeps errors at a minimum.
 */
struct SequenceParas {
  bool operator==(const SequenceParas &) const = default;

  /** Required autocorrelation similarity to keep the sequency going.
   * This uses cosine similarity as basis, which can get a value in the range -1
   * to 1.
   * - A value of 1 means that the autocorrelation must be the same (or
   *   scaled) as the previous one to keep the sequency going.
   * -  A value of 0 means, keep the sequence going even when there is no
   *    similarity.
   */
  float required_autocorrelation_similarity{0.5};

  /** Maximum allowed frequency change to keep the sequence going.
   * This is relative to the base frequency. So the value should normally
   * much less than 1 (value of one would allow any frequency from 0 to 2 times.
   */
  float allowed_frequency_change{0.1};

  /** Lock-in in at a frequency only if the sequency has the given size. */
  std::size_t lockin_length{2};
};

class PitchFinder {
public:
  struct History {
    std::int64_t seq_id{0};
    std::size_t seq_count{0};
    float seq_max_rms{0};
  };

  class Result {
  public:
    /** Return spectrum. */
    [[nodiscard]] std::span<const std::complex<float>> spectrum() const;

    /** Return squared spectrum. */
    [[nodiscard]] std::span<const float> spectrum_squared() const;

    /** Return autocorrelation.
     * @note For computing the autocorrelation, the underlying storage is larger
     * due to zero-padding, but we only return the relevant part here.
     */
    [[nodiscard]] std::span<const float> autocorrelation() const;

    std::array<float, 2> spectrum_squared_range;
    std::array<float, 2> autocorrelation_range;

    AutocorrelationBasedPitchResult autocorrelation_based_pitch;
    HarmonicsBasedPitchResult harmonics_based_pitch;
    History history;

    [[nodiscard]] float frequency() const;

    /** Start index of underlying samples. */
    std::size_t samples_start_index{0};
    /** Root mean square of signal. */
    float root_mean_square{0};
    /** Frequency step in spectrum. */
    float df{0};
    /** Time step in autocorrelation. */
    float dt{0};

  private:
    void clear();
    friend class PitchFinder;
    std::vector<std::complex<float>> _spectrum;
    std::vector<float> _spectrum_squared;
    std::vector<float> _autocorrelation;
  };

  PitchFinder() = default;
  PitchFinder(std::size_t chunk_size, int sample_rate, float frequency_min,
              float frequency_max, float loss_compensation,
              const SequenceParas &seq_paras,
              const HarmonicFinder::Paras &harmonic_finder_paras);

  void detect_autocorrelation_based(
      std::span<const float> samples, std::size_t samples_start_index,
      Result &result,
      std::optional<std::reference_wrapper<const Result>> previous_result)
      const;

  void detect_autocorrelation_and_spectrum_based(
      std::span<const float> samples, std::size_t samples_start_index,
      Result &result,
      std::optional<std::reference_wrapper<const Result>> previous_result)
      const;

  [[nodiscard]] HarmonicFinder
  create_harmonic_finder(const Result &result,
                         std::optional<std::reference_wrapper<const Result>>
                             previous_result) const;

private:
  void init_result_with_spectrum_and_autocorrelation(
      Result &result, std::span<const float> samples,
      std::size_t samples_start_index) const;

  /** FFT for autocorrelation. */
  r2fft::RFFT<float> fft;
  /** Compact fft for direct evaluation of samples */
  r2fft::RFFT<float> fft_compact;
  /** Window for direct fft. */
  std::vector<float> windowing_function;

  /** Minimum allowed frequency to detect. */
  float frequency_min{0};
  /** Maximum allowed frequency to detect. */
  float frequency_max{0};
  /** Sample rate of signal. */
  int sample_rate{0};
  /** Time step of signal. */
  float dt{0};

  float loss_compensation{0};

  SequenceParas seq_paras{};

  HarmonicFinder::Paras harmonic_finder_paras{};
};

} // namespace pitchfinder

#endif
