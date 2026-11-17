#include "pitchfinder/pitch_finder.h"
#include "pitchfinder/autocorrelation.h"
#include "pitchfinder/autocorrelation_based_frequency.h"
#include "pitchfinder/harmonic_finder.h"
#include "pitchfinder/harmonics_energy.h"
#include "pitchfinder/harmonics_statistics.h"
#include "pitchfinder/r2fft.h"
#include "pitchfinder/windowing.h"

#include <algorithm>
#include <complex>
#include <format>
#include <functional>
#include <numeric>
#include <optional>
#include <stdexcept>

namespace pitchfinder {

namespace {

bool check_sequence_similarity(
    const PitchFinder::Result &result,
    std::optional<std::reference_wrapper<const PitchFinder::Result>>
        previous_result,
    const float required_autocorrelation_similarity) {
  if (!previous_result.has_value())
    return false;

  //----------------------------------------------------------------------------
  // General compatibility checks.
  //----------------------------------------------------------------------------
  const auto &previous_result_value = previous_result->get();

  if (previous_result_value.frequency() == 0)
    return false;

  const auto ac = result.autocorrelation();
  const auto ac_p = previous_result_value.autocorrelation();
  if (ac.size() != ac_p.size())
    return false;

  //----------------------------------------------------------------------------
  // Check similarity of autocorrelation.
  //----------------------------------------------------------------------------
  if (required_autocorrelation_similarity >= 1)
    return false;

  float coef{0};
  float sqr1{0};
  float sqr2{0};

  for (std::size_t i = 0; i < ac.size(); ++i) {
    const auto a1 = ac[i];
    const auto a2 = ac_p[i];
    sqr1 += a1 * a1;
    sqr2 += a2 * a2;
    coef += a1 * a2;
  }
  if (sqr1 == 0 || sqr2 == 0)
    return false;
  // 0 -> not similar, 1 -> same
  const auto ac_similarity = coef / std::sqrt(sqr1 * sqr2);

  if (ac_similarity < required_autocorrelation_similarity)
    return false;

  return true;
}

template <typename TOut, typename TIn>
std::span<TOut> span_cast(std::span<TIn> c) {
  return std::span<TOut>(reinterpret_cast<TOut *>(c.data()),
                         reinterpret_cast<TOut *>(c.data() + c.size()));
}

} // namespace

void HarmonicsBasedPitchResult::clear() {
  harmonics.clear();
  frequency = 0;
  firstly_proposed_frequency = 0;
}
void PitchFinder::Result::clear() {
  root_mean_square = 0;
  autocorrelation_based_pitch = AutocorrelationBasedPitchResult();
  harmonics_based_pitch.clear();
  samples_start_index = 0;
  _spectrum.clear();
  _spectrum_squared.clear();
  _autocorrelation.clear();
  history = History();
  df = 0;
  dt = 0;
  spectrum_squared_range = {float{0}, float{0}};
  autocorrelation_range = {float{0}, float{0}};
}

std::span<const std::complex<float>> PitchFinder::Result::spectrum() const {
  return _spectrum;
}
std::span<const float> PitchFinder::Result::spectrum_squared() const {
  return _spectrum_squared;
}

std::span<const float> PitchFinder::Result::autocorrelation() const {
  std::span<const float> a = _autocorrelation;
  return a.first(_autocorrelation.size() / 2);
}

float PitchFinder::Result::frequency() const {
  if (harmonics_based_pitch.frequency > 0) {
    return harmonics_based_pitch.frequency;
  } else if (autocorrelation_based_pitch.frequency > 0) {
    return autocorrelation_based_pitch.frequency;
  }
  return 0;
}

PitchFinder::PitchFinder(const std::size_t chunk_size, const int sample_rate,
                         const float frequency_min, const float frequency_max,
                         const float loss_compensation,
                         const SequenceParas &seq_paras,
                         const HarmonicFinder::Paras &harmonic_finder_paras)
    : fft(2 * chunk_size, r2fft::Invariant::Amplitude),
      fft_compact(chunk_size, r2fft::Invariant::Amplitude),
      windowing_function(chunk_size), frequency_min(frequency_min),
      frequency_max(frequency_max), sample_rate(sample_rate),
      dt(float{1} / static_cast<float>(sample_rate)),
      loss_compensation(loss_compensation), seq_paras(seq_paras),
      harmonic_finder_paras(harmonic_finder_paras) {

  set_window(harmonic_finder_paras.window_type, windowing_function);
}

void PitchFinder::detect_autocorrelation_based(
    std::span<const float> samples, const std::size_t samples_start_index,
    Result &result,
    std::optional<std::reference_wrapper<const Result>> previous_result) const {
  init_result_with_spectrum_and_autocorrelation(result, samples,
                                                samples_start_index);

  // spectrum for autocorrelation is produced with zero-padding
  // for visualization, we do not need the increased resolution, so we
  // remove it
  const auto nspec_reduced = result._spectrum.size() / 2 + 1;
  for (std::size_t i = 1; i < nspec_reduced; ++i) {
    result._spectrum[i] = result._spectrum[2 * i];
  }
  result._spectrum.resize(nspec_reduced);
  result.df *= 2;

  result._spectrum_squared.resize(result.spectrum().size());
  std::ranges::transform(result.spectrum(), result._spectrum_squared.begin(),
                         [](const auto &s) { return std::norm(s); });
  if (!result._spectrum_squared.empty()) {
    const auto spec_range =
        std::ranges::minmax_element(result._spectrum_squared);
    result.spectrum_squared_range = {*spec_range.min, *spec_range.max};
  }

  // done preparing, start evaluation
  const auto is_sequence_similar = check_sequence_similarity(
      result, previous_result, seq_paras.required_autocorrelation_similarity);

  // try quick find based on previous result if available
  if (is_sequence_similar &&
      previous_result->get().history.seq_count >= seq_paras.lockin_length) {
    const auto &previous_result_value = previous_result->get();
    const auto previous_freq = previous_result_value.frequency();
    const auto pitch = find_similar_autocorrelation_based_pitch(
        result.autocorrelation(), previous_freq, dt, frequency_min,
        frequency_max, seq_paras.allowed_frequency_change);

    if (pitch.has_value()) {
      result.autocorrelation_based_pitch = pitch.value();
    }
  }

  // global find if previous if was not successful
  if (result.autocorrelation_based_pitch.frequency == 0) {
    if (loss_compensation == 0) {
      const auto pitch = find_autocorrelation_based_pitch(
          result.autocorrelation(), dt, frequency_min, frequency_max);
      if (pitch.has_value())
        result.autocorrelation_based_pitch = pitch.value();
    } else {
      const auto pitch = find_autocorrelation_based_pitch(
          result.autocorrelation(), loss_compensation, dt, frequency_min,
          frequency_max);
      if (pitch.has_value())
        result.autocorrelation_based_pitch = pitch.value();
    }
  }

  if (previous_result.has_value()) {
    const auto &previous_result_value = previous_result->get();
    const auto freq_prev = previous_result_value.frequency();
    const auto freq_now = result.frequency();
    if (is_sequence_similar && freq_prev > 0 &&
        std::abs(freq_now - freq_prev) / freq_prev <
            seq_paras.allowed_frequency_change) {
      result.history.seq_id = previous_result_value.history.seq_id;
      result.history.seq_count = previous_result_value.history.seq_count + 1;
      result.history.seq_max_rms = std::max(
          previous_result_value.history.seq_max_rms, result.root_mean_square);
    } else {
      result.history.seq_id = previous_result->get().history.seq_id + 1;
    }
  }
}

void PitchFinder::detect_autocorrelation_and_spectrum_based(
    std::span<const float> samples, const std::size_t samples_start_index,
    Result &result,
    std::optional<std::reference_wrapper<const Result>> previous_result) const {

  init_result_with_spectrum_and_autocorrelation(result, samples,
                                                samples_start_index);

  const auto is_sequence_similar = check_sequence_similarity(
      result, previous_result, seq_paras.required_autocorrelation_similarity);

  // try quick find based on previous result if available
  if (is_sequence_similar) {
    const auto &previous_result_value = previous_result->get();
    const auto previous_freq = previous_result_value.frequency();
    const auto pitch = find_similar_autocorrelation_based_pitch(
        result.autocorrelation(), previous_freq, dt, frequency_min,
        frequency_max, seq_paras.allowed_frequency_change);

    if (pitch.has_value()) {
      result.autocorrelation_based_pitch = pitch.value();
    }
  }

  // global find if previous if was not successful
  if (result.autocorrelation_based_pitch.frequency == 0) {
    if (loss_compensation == 0) {
      const auto pitch = find_autocorrelation_based_pitch(
          result.autocorrelation(), dt, frequency_min, frequency_max);
      if (pitch.has_value())
        result.autocorrelation_based_pitch = pitch.value();
    } else {
      const auto pitch = find_autocorrelation_based_pitch(
          result.autocorrelation(), loss_compensation, dt, frequency_min,
          frequency_max);
      if (pitch.has_value())
        result.autocorrelation_based_pitch = pitch.value();
    }
  }

  // recompute spectrum with window
  result._spectrum.resize(samples.size() / 2 + 1);
  auto samples_s = span_cast<float, std::complex<float>>(result._spectrum)
                       .first(samples.size());
  std::ranges::transform(windowing_function, samples, samples_s.begin(),
                         [](auto a, auto b) { return a * b; });
  fft_compact.fft(samples_s, result._spectrum);
  result._spectrum_squared.resize(result.spectrum().size());
  std::ranges::transform(result.spectrum(), result._spectrum_squared.begin(),
                         [](const auto &s) { return std::norm(s); });
  if (!result._spectrum_squared.empty()) {
    const auto spec_range =
        std::ranges::minmax_element(result._spectrum_squared);
    result.spectrum_squared_range = {*spec_range.min, *spec_range.max};
  }

  result.df = float{1} / (static_cast<float>(samples.size()) * dt);

  const auto harmonic_finder = create_harmonic_finder(result, previous_result);

  if (result.autocorrelation_based_pitch.frequency > 0) {
    result.harmonics_based_pitch.firstly_proposed_frequency =
        result.autocorrelation_based_pitch.frequency;
  } else if (is_sequence_similar) {
    result.harmonics_based_pitch.firstly_proposed_frequency =
        previous_result->get().frequency();
  } else {
    result.harmonics_based_pitch.firstly_proposed_frequency =
        harmonic_finder.global_maximum_frequency();
  }

  auto harmonic_check_range = harmonic_finder_paras.harmonic_check_range;

  if (is_sequence_similar &&
      previous_result->get().history.seq_count >= seq_paras.lockin_length) {
    const auto &previous_result_value = previous_result->get();
    const auto previous_freq = previous_result_value.frequency();
    harmonic_check_range[0] = harmonic_check_index(
        result.harmonics_based_pitch.firstly_proposed_frequency, previous_freq);
    harmonic_check_range[1] = harmonic_check_range[0];
  }

  // if (is_sequence_similar) {
  //   std::cout << "sim seq = " << is_sequence_similar
  //             << " seq_cnt = " << previous_result->get().history.seq_count
  //             << ", H check range: " << harmonic_check_range[0] << " - "
  //             << harmonic_check_range[1] << std::endl;
  // } else {
  //   std::cout << "sim seq = " << is_sequence_similar
  //             << ", H check range: " << harmonic_check_range[0] << " - "
  //             << harmonic_check_range[1] << std::endl;
  // }

  harmonic_finder.find_best_matching_harmonics(
      result.harmonics_based_pitch.firstly_proposed_frequency,
      result.harmonics_based_pitch.harmonics, harmonic_check_range);

  // if failed to find harmonics, allow checking other harmonics
  if (harmonic_check_range[0] == harmonic_check_range[1] &&
      result.harmonics_based_pitch.harmonics.empty()) {
    harmonic_finder.find_best_matching_harmonics(
        result.harmonics_based_pitch.firstly_proposed_frequency,
        result.harmonics_based_pitch.harmonics, std::nullopt);
  }

  HarmonicsStatistics stat(result.harmonics_based_pitch.harmonics,
                           result._spectrum_squared);
  result.harmonics_based_pitch.frequency = stat.frequency;
  result.harmonics_based_pitch.energy = HarmonicsEnergy(
      result.harmonics_based_pitch.harmonics, result.spectrum_squared());

  if (previous_result.has_value()) {
    const auto &previous_result_value = previous_result->get();
    const auto freq_prev = previous_result_value.frequency();
    const auto freq_now = result.frequency();
    if (is_sequence_similar && freq_prev > 0 &&
        std::abs(freq_now - freq_prev) / freq_prev <
            seq_paras.allowed_frequency_change) {
      result.history.seq_id = previous_result_value.history.seq_id;
      result.history.seq_count = previous_result_value.history.seq_count + 1;
      result.history.seq_max_rms = std::max(
          previous_result_value.history.seq_max_rms, result.root_mean_square);
    } else {
      result.history.seq_id = previous_result->get().history.seq_id + 1;
    }
  }
}

HarmonicFinder PitchFinder::create_harmonic_finder(
    const Result &result,
    std::optional<std::reference_wrapper<const Result>> previous_result) const {
  const auto spectrum_previous = previous_result.has_value()
                                     ? previous_result->get().spectrum()
                                     : std::span<const std::complex<float>>();
  const float time_shift =
      previous_result.has_value()
          ? dt * static_cast<float>(result.samples_start_index -
                                    previous_result->get().samples_start_index)
          : 0;
  // LOGV("has previous_value: %b, time_shift: %f", previous_result.has_value(),
  //      time_shift);
  HarmonicFinder harmonic_finder(result.spectrum(), result._spectrum_squared,
                                 spectrum_previous, time_shift, result.df,
                                 frequency_min, frequency_max,
                                 harmonic_finder_paras);
  return harmonic_finder;
}

void PitchFinder::init_result_with_spectrum_and_autocorrelation(
    Result &result, std::span<const float> samples,
    const std::size_t samples_start_index) const {
  result.clear();
  result.samples_start_index = samples_start_index;

  if (2 * samples.size() != fft.size()) {
    throw std::runtime_error(
        std::format("PitchFinder: Class expects sample chunk sizes of {}, but "
                    "got {} values.",
                    fft.size(), samples.size()));
  }
  result.root_mean_square =
      std::sqrt(std::inner_product(samples.begin(), samples.end(),
                                   samples.begin(), float{0}) /
                static_cast<float>(samples.size()));

  if (result._spectrum.size() != fft.size() / 2 + 1) {
    result._spectrum.resize(fft.size() / 2 + 1);
  }

  if (result._autocorrelation.size() != fft.size()) {
    result._autocorrelation.resize(fft.size());
  }

  autocorrelate(samples, result._spectrum, result._autocorrelation, fft);
  result.dt = dt;
  // autocorrelation doubles this signal, thus we need 2 times the sample length
  result.df = float{1} / (static_cast<float>(2 * samples.size()) * dt);

  if (const auto ac = result.autocorrelation(); !ac.empty()) {
    const auto ac_range = std::ranges::minmax_element(ac);
    result.autocorrelation_range = {*ac_range.min, *ac_range.max};
  }

  // result._spectrum_squared.resize(result.spectrum().size());
  // std::ranges::transform(result.spectrum(), result._spectrum_squared.begin(),
  //                        [](const auto &s) { return std::norm(s); });
}

} // namespace pitchfinder
