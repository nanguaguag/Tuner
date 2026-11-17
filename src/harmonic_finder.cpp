#include "pitchfinder/harmonic_finder.h"
#include "pitchfinder/accurate_spectrum_peak_frequency.h"
#include "pitchfinder/harmonic.h"
#include "pitchfinder/harmonic_predictor.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <type_traits>
#include <utility>

namespace pitchfinder {

namespace {
/** Search for a local maximum.
 * @param values Range in which a local maximum is found.
 * @param ifirst First allowed index to be a maximum (included).
 * @param ilast Last allowed index to be a maximum (included).
 * @return Index of highest maximum within the range or 0 in case that no local
 * maximum is within the range.
 */
std::size_t find_index_of_highest_maximum(std::span<const float> values,
                                          const std::ptrdiff_t ifirst,
                                          const std::ptrdiff_t ilast) {
  assert(ifirst > 0);
  assert(ilast < values.size() - 1);

  auto vmax = std::numeric_limits<float>::lowest();
  std::size_t index_at_maximum = 0;
  for (std::ptrdiff_t i = ifirst; i <= ilast; ++i) {
    const auto j = static_cast<std::size_t>(i);
    if (values[j] > values[j - 1] && values[j] > values[j + 1] &&
        values[j] > vmax) {
      vmax = values[j];
      index_at_maximum = j;
    }
  }
  return index_at_maximum;
}

bool all_harmonics_dividable_by(std::span<const Harmonic> harmonics,
                                const int i) {
  return std::ranges::all_of(
      harmonics, [i](const auto &h) { return h.harmonic_number % i == 0; });
}

bool check_for_common_divisor(std::span<const Harmonic> harmonics) {
  return ((harmonics.size() == 1 && harmonics[0].harmonic_number > 1) ||
          all_harmonics_dividable_by(harmonics, 2) ||
          all_harmonics_dividable_by(harmonics, 3));
}

} // namespace

float harmonic_check_index_to_fbase(const float harmonic_frequency,
                                    const int harmonic_check_index) {
  return harmonic_check_index < 0
             ? harmonic_frequency /
                   static_cast<float>(
                       1 - harmonic_check_index) //  i.e. / 2, / 3, ...
             : harmonic_frequency *
                   static_cast<float>(
                       1 + harmonic_check_index); // i.e.  * 1, * 2, ...
}

int harmonic_check_index(const float harmonic_frequency,
                         const float base_frequency) {
  // fb < fh (or i < 0):
  //     fb = fh / (1 - i)
  // <=> 1 - i = fh / fb
  // <=>     i = 1 - fh / fb
  //
  // fh <= fb (or i >= 0):
  //     fb = fh * (1 + i)
  // <=> 1 + i = fb / fh
  // <=>     i = fb / fh - 1
  return base_frequency < harmonic_frequency
             ? static_cast<int>(
                   std::round(1 - harmonic_frequency / base_frequency))
             : static_cast<int>(
                   std::round(base_frequency / harmonic_frequency - 1));
}

std::pair<int, int> harmonic_check_index_range(const float harmonic_frequency,
                                               const float base_frequency_min,
                                               const float base_frequency_max) {
  // fmin < fh (or i < 0):
  //     fmin <= fh / (1 - i)
  // <=> 1 - i <= fh / fmin
  // <=>     i >= 1 - fh / fmin
  //    ->  imin = ceil(1 - fh / fmin)
  //
  // fmin >= fh (or i >= 0):
  //     fmin <= fh * (1 + i)
  // <=> 1 + i >= fmin / fh
  // <=>     i >= fmin / fh - 1
  //    -> imin = ceil(fmin / fh - 1)
  const int imin = base_frequency_min < harmonic_frequency
                       ? static_cast<int>(std::ceil(1 - harmonic_frequency /
                                                            base_frequency_min))
                       : static_cast<int>(std::ceil(
                             base_frequency_min / harmonic_frequency - 1));

  // fmax < fh (or i < 0):
  //     fmax >= fh / (1 - i)
  // <=> 1 - i >= fh / fmax
  // <=>     i <= 1 - fh / fmax
  //    ->  imax = floor(1 - fh / fmax)
  //
  // fmax >= fh (or i >= 0):
  //     fmax >= fh * (1 + i)
  // <=> 1 + i <= fmax / fh
  // <=>     i <= fmax / fh - 1
  //    -> imax = floor(fmax / fh - 1)

  const int imax =
      base_frequency_max < harmonic_frequency
          ? static_cast<int>(
                std::floor(1 - harmonic_frequency / base_frequency_max))
          : static_cast<int>(
                std::floor(base_frequency_max / harmonic_frequency - 1));
  return std::make_pair(imin, imax);
}

HarmonicFinder::HarmonicFinder(
    std::span<const std::complex<float>> spectrum,
    std::span<const float> spectrum_squared,
    std::span<const std::complex<float>> spectrum_previous,
    const float spectrum_time_shift, const float df, const float frequency_min,
    const float frequency_max, const Paras &paras)
    : spectrum(spectrum), spectrum_previous(spectrum_previous),
      spectrum_squared(spectrum_squared),
      spectrum_time_shift(spectrum_time_shift), df(df),
      frequency_min(frequency_min), frequency_max(frequency_max), paras(paras),
      global_maximum_index(find_global_maximum_index()),
      _global_maximum_frequency(frequency(global_maximum_index)) {}

void HarmonicFinder::reset(
    std::span<const std::complex<float>> spectrum,
    std::span<const float> spectrum_squared,
    std::span<const std::complex<float>> spectrum_previous,
    const float spectrum_time_shift, const float df, const float frequency_min,
    const float frequency_max, const Paras &paras) {
  this->spectrum = spectrum;
  this->spectrum_squared = spectrum_squared;
  this->spectrum_previous = spectrum_previous;
  this->spectrum_time_shift = spectrum_time_shift;
  this->df = df;
  this->frequency_min = frequency_min;
  this->frequency_max = frequency_max;
  this->paras = paras;
  this->global_maximum_index = find_global_maximum_index();
  this->_global_maximum_frequency = frequency(global_maximum_index);
}

void HarmonicFinder::complete_harmonics(
    const Harmonic &initial_harmonic, std::vector<Harmonic> &harmonics) const {
  // harmonics.clear();
  complete_harmonics_impl(initial_harmonic, harmonics);
}

void HarmonicFinder::complete_harmonics(
    const DetailedHarmonic &initial_harmonic,
    std::vector<DetailedHarmonic> &harmonics) const {
  complete_harmonics_impl(initial_harmonic, harmonics);
}

void HarmonicFinder::find_best_matching_harmonics(
    const float frequency, std::vector<Harmonic> &harmonics,
    const std::optional<std::array<int, 2>> harmonic_check_range) const {
  harmonics.clear();
  float best_rating{0};

  const auto harmonic_check_predef =
      harmonic_check_range.value_or(paras.harmonic_check_range);

  const auto frequency_init =
      frequency == 0 ? _global_maximum_frequency : frequency;

  const auto harmonic_check_bounds =
      harmonic_check_index_range(frequency_init, frequency_min, frequency_max);

  const auto harmonic_check_min =
      std::max(harmonic_check_bounds.first, harmonic_check_predef[0]);
  const auto harmonic_check_max =
      std::min(harmonic_check_bounds.second, harmonic_check_predef[1]);

  for (int check_index = harmonic_check_min; check_index <= harmonic_check_max;
       ++check_index) {
    const auto freq_base =
        harmonic_check_index_to_fbase(frequency_init, check_index);
    const auto initial_harmonic = find_initial_harmonic(freq_base);

    if (initial_harmonic.has_value()) {
      const auto num_harmonics_before = harmonics.size();
      // this will append the new harmonics to "harmonics", we will
      // delete the part, which is rated worse later on
      complete_harmonics(initial_harmonic.value(), harmonics);
      std::span<const Harmonic> harmonics_span(harmonics);
      const auto new_harmonics = harmonics_span.subspan(num_harmonics_before);
      const auto rating = compute_rating(new_harmonics);
      const auto has_common_divisors = check_for_common_divisor(new_harmonics);
      // std::cout << "har: " << check_index
      //           << ", Num_harmonics = " << num_harmonics_before << "/"
      //           << new_harmonics.size() << ", rating = " << rating
      //           << " f = " << freq_base
      //           << ", init h = " << initial_harmonic->harmonic_number
      //           << " ["; //
      // for (const auto &h : new_harmonics) {
      //   std::cout << h.harmonic_number << ", ";
      // }
      // std::cout << "]" << std::endl;

      // we allow common divisors, but just with a very low rating
      if (num_harmonics_before == 0 && !has_common_divisors) {
        // use the new harmonics as new best option
        best_rating = rating;
      } else if (num_harmonics_before == 0 && has_common_divisors) {
        // use the new harmonics as new best option
        // but leave rating at 0, since having common divisors is normally
        // bad.
      } else if (rating > best_rating && !has_common_divisors) {
        // use the new harmonics, since they are the best option
        std::ranges::copy(new_harmonics, harmonics.begin());
        harmonics.resize(harmonics.size() - num_harmonics_before);
        best_rating = rating;
      } else if (best_rating == 0 && has_common_divisors) {
        // use the new harmonics, since they are the best option
        // leave rating at 0, since having common divisors is normally
        // bad
        std::ranges::copy(new_harmonics, harmonics.begin());
        harmonics.resize(harmonics.size() - num_harmonics_before);
      } else {
        // this simply discards the last determined harmonics
        harmonics.resize(num_harmonics_before);
      }
    }
  }
}

template <typename H>
std::optional<H>
HarmonicFinder::find_initial_harmonic_impl(const float base_frequency) const {
  constexpr int MAX_HARMONIC = 5;
  // constexpr float MAX_HARMONIC_TOLERANCE = 0.1;
  const auto harmonic_float = _global_maximum_frequency / base_frequency;
  const auto harmonic = std::round(harmonic_float);
  const auto harmonic_error = std::abs(harmonic - harmonic_float);
  // std::cout << "Harmonic error=" << harmonic_error
  //           << ", glob max freq = " << _global_maximum_frequency
  //           << ", base=" << base_frequency << std::endl;

  // the cheap way, starting from the peak, mostly this should be fine
  if (harmonic > 0 && harmonic_error <= paras.allowed_tolerance) {
    if constexpr (std::is_same_v<H, Harmonic>) {
      return Harmonic{static_cast<int>(harmonic), _global_maximum_frequency,
                      global_maximum_index};
    } else if constexpr (std::is_same_v<H, DetailedHarmonic>) {
      return DetailedHarmonic{
          static_cast<int>(harmonic),
          _global_maximum_frequency,
          global_maximum_index,
          _global_maximum_frequency,
          base_frequency * (harmonic - paras.allowed_tolerance),
          base_frequency * (harmonic + paras.allowed_tolerance),
          1,
          peak_to_noise_ratio(_global_maximum_frequency / df,
                              paras.mean_radius_limit),
          FailedReason::Success};
    } else {
      throw std::runtime_error("Harmonic type not handled.");
    }
  }

  const auto df_inv = float{1} / df;
  const auto search_radius_float =
      paras.allowed_tolerance * base_frequency * df_inv;

  for (int h = 1; h <= MAX_HARMONIC; ++h) {
    const auto frequency = base_frequency * static_cast<float>(h);
    if (frequency > frequency_max)
      break;

    const auto center_index_float = frequency * df_inv;
    const auto [max_index, freq_acc] =
        find_local_maximum(center_index_float, search_radius_float);
    if (max_index > 0) {
      if constexpr (std::is_same_v<H, Harmonic>) {
        return Harmonic{h, freq_acc, max_index};
      } else if constexpr (std::is_same_v<H, DetailedHarmonic>) {
        return DetailedHarmonic{
            h,
            freq_acc,
            max_index,
            frequency,
            base_frequency * (static_cast<float>(h) - paras.allowed_tolerance),
            base_frequency * (static_cast<float>(h) + paras.allowed_tolerance),
            1,
            peak_to_noise_ratio(freq_acc / df, paras.mean_radius_limit),
            FailedReason::Success};
      } else {
        throw std::runtime_error("Harmonic type not handled.");
      }
    }
  }
  return std::nullopt;
}

template <typename H>
void HarmonicFinder::complete_harmonics_impl(const H &initial_harmonic,
                                             std::vector<H> &harmonics) const {
  // harmonics.clear();
  const auto num_harmonics_before = harmonics.size();
  const auto df_inv = float{1} / df;
  const auto fbase = initial_harmonic.base_frequency();
  // const auto threshold = paras.required_relative_threshold *
  //                        spectrum_squared[initial_harmonic.spectrum_index];
  const auto threshold = paras.required_relative_threshold *
                         spectrum_squared[global_maximum_index];
  harmonics.push_back(initial_harmonic);

  const auto search_radius_float = (paras.allowed_tolerance * fbase) * df_inv;
  const auto mean_radius_max = std::max(float{1.55}, fbase / (2 * df));
  const auto mean_radius = std::min(mean_radius_max, paras.mean_radius_limit);
  // std::cout << "----------------" << std::endl;
  // std::cout << "fbase = " << fbase << " Hz, Mean radius: " << mean_radius
  //           << std::endl;
  HarmonicPredictor predictor;
  predictor.add(initial_harmonic.harmonic_number, initial_harmonic.frequency);
  // std::cout << "Initial harmonic " << initial_harmonic.harmonic_number
  //           << " spec_sqr=" <<
  //           spectrum_squared[initial_harmonic.spectrum_index]
  //           << std::endl;
  for (int increment = -1; increment <= 1; increment += 2) {
    auto previously_found_harmonic = initial_harmonic;
    auto probable_harmonic_number =
        previously_found_harmonic.harmonic_number + increment;
    std::size_t gap_size{0};

    while (gap_size <= paras.max_gap && probable_harmonic_number > 0) {
      const auto freq_x = predictor.predict(probable_harmonic_number);
      const auto center_index_float = freq_x * df_inv;

      if (center_index_float > spectrum_squared.size() ||
          center_index_float < float{0.5} || freq_x < frequency_min ||
          freq_x > frequency_max)
        break;

      const auto [max_index_loc, max_index_freq] =
          find_local_maximum(center_index_float, search_radius_float);

      auto failed_reason = FailedReason::Success;
      if (max_index_loc == 0) {
        failed_reason = FailedReason::NoLocalMaximum;
      } else if (max_index_loc == previously_found_harmonic.spectrum_index) {
        failed_reason = FailedReason::TooCloseToNeighboringHarmonic;
      } else if (spectrum_squared[max_index_loc] <= threshold) {
        failed_reason = FailedReason::BelowThreshold;
      } else if (peak_to_noise_ratio(max_index_freq * df_inv, mean_radius) <
                 paras.required_peak_to_noise_ratio) {
        failed_reason = FailedReason::PeakToNoiseRatioTooLow;
      }

      if (failed_reason == FailedReason::Success) {
        predictor.add(probable_harmonic_number, max_index_freq);
        if constexpr (std::is_same_v<H, Harmonic>) {
          harmonics.emplace_back(probable_harmonic_number, max_index_freq,
                                 max_index_loc);
        } else if constexpr (std::is_same_v<H, DetailedHarmonic>) {
          harmonics.emplace_back(
              probable_harmonic_number, max_index_freq, max_index_loc, freq_x,
              freq_x - df * search_radius_float,
              freq_x + df * search_radius_float, mean_radius,
              peak_to_noise_ratio(max_index_freq * df_inv, mean_radius),
              failed_reason);
        }
        previously_found_harmonic = harmonics.back();
        gap_size = 0;
      } else {
        // for detailed harmonics, we also stored the failed ones
        if constexpr (std::is_same_v<H, DetailedHarmonic>) {
          harmonics.emplace_back(
              probable_harmonic_number,
              max_index_freq == 0 ? freq_x : max_index_freq, max_index_loc,
              freq_x, freq_x - df * search_radius_float,
              freq_x + df * search_radius_float, mean_radius,
              max_index_freq == 0
                  ? float{0}
                  : peak_to_noise_ratio(max_index_freq * df_inv, mean_radius),
              failed_reason);
        }
        gap_size += 1;
      }
      probable_harmonic_number += increment;
    }
  }

  std::sort(harmonics.begin() +
                static_cast<std::ptrdiff_t>(num_harmonics_before),
            harmonics.end(), [](const auto &a, const auto &b) {
              return a.harmonic_number < b.harmonic_number;
            });
}

float HarmonicFinder::frequency(const std::size_t index) const {
  return accurate_spectrum_peak_frequency(index, spectrum_previous, spectrum,
                                          df, spectrum_time_shift);
}

float HarmonicFinder::check_local_maximum(const std::size_t index,
                                          const float fmin,
                                          const float fmax) const {
  if (index == 0 || index >= spectrum.size() - 1)
    return 0;
  if (spectrum_squared[index - 1] >= spectrum_squared[index] ||
      spectrum_squared[index + 1] >= spectrum_squared[index])
    return 0;

  const auto f = frequency(index);

  return f >= fmin && f <= fmax ? f : 0;
}

std::size_t HarmonicFinder::find_global_maximum_index() const {
  const auto index_begin = std::max(
      std::size_t{1}, static_cast<std::size_t>(std::ceil(frequency_min / df)));
  const auto index_end =
      std::min(spectrum_squared.size() - std::size_t{1},
               static_cast<std::size_t>(std::floor(frequency_max / df)) +
                   std::size_t{1});
  if (index_end <= index_begin)
    return 0;

  const auto num_search = index_end - index_begin;
  const auto search_span = spectrum_squared.subspan(index_begin, num_search);

  // check fast way, for all normal cases, this should succeed
  const auto index =
      static_cast<std::size_t>(std::ranges::max_element(search_span) -
                               search_span.begin() + index_begin);
  const auto f = check_local_maximum(index, frequency_min, frequency_max);
  // std::cout << "Glob max: " << f << " at index " << index
  //           << ", df*index=" << (df * index) << std::endl;
  if (f > 0)
    return index;

  // everything zero ...
  if (spectrum_squared[index] == 0)
    return 0;

  // expensive way to check, needed if the values at the boundaries are higher
  // than values inside, so we really must do maximum checks for each element
  float mvalue = 0;
  std::size_t mindex = 0;
  // don't check the boundaries here, we do this afterwards, since we cannot
  // be sure that the accurate frequency at the boundaries is within the
  // allowed range
  for (std::size_t i = index_begin + 1; i < index_end - 1; ++i) {
    if (spectrum_squared[i - 1] < spectrum_squared[i] &&
        spectrum_squared[i + 1] < spectrum_squared[i] &&
        spectrum_squared[i] > mvalue) {
      mvalue = spectrum_squared[i];
      mindex = i;
    }
  }

  // check if boundaries have higher values and are a local maximum
  if (spectrum_squared[index_begin] > mvalue) {
    const auto flm =
        check_local_maximum(index_begin, frequency_min, frequency_max);
    if (flm > 0) {
      mvalue = spectrum_squared[index_begin];
      mindex = index_begin;
    }
  }

  if (spectrum_squared[index_end - 1] > mvalue) {
    const auto flm =
        check_local_maximum(index_end - 1, frequency_min, frequency_max);
    if (flm > 0) {
      mvalue = spectrum_squared[index_end - 1];
      mindex = index_end - 1;
    }
  }
  return mindex;
}

std::pair<std::size_t, float>
HarmonicFinder::find_local_maximum(const float center_index,
                                   const float search_radius) const {
  assert(spectrum_squared.size() > 2);
  const auto fmin = df * (center_index - search_radius);
  const auto fmax = df * (center_index + search_radius);

  // we add/subtract 0.5 for the limits, since the accurate frequency
  // detection can provide frequencies for indices, which are 0.5
  // higher/lower. The 0.5 is without proof for now, but tests show, that this
  // is what actually can happen however, the uncertainty that we do not know
  // the exact frequency can lead to frequencies out of bounds, making
  // everything a bit complex.

  // if indices are within this radius, the frequency is definitely within
  // the allowed bounds
  const auto safe_search_radius = search_radius - static_cast<float>(0.5);

  const auto index_first = static_cast<std::size_t>(
      std::max(std::ceil(center_index - safe_search_radius), float{1}));
  const auto index_last = std::min(
      static_cast<std::size_t>(std::floor(center_index + safe_search_radius)),
      (spectrum_squared.size()) - std::size_t{2});

  // find the maximum within the indices, which are definitely within the
  // allowed frequency range.
  const auto index_at_maximum = find_index_of_highest_maximum(
      spectrum_squared, static_cast<std::ptrdiff_t>(index_first),
      static_cast<std::ptrdiff_t>(index_last));
  const auto ssqr_max =
      index_at_maximum == 0 ? float{0} : spectrum_squared[index_at_maximum];

  const auto boundary_index_front = index_first - 1;
  const auto boundary_index_back = index_last + 1;
  // std::cout << "safe index = " << index_first << " -- " << index_last
  //           << " boundaries = " << boundary_index_front << ", "
  //           << boundary_index_back << std::endl;
  // this indexing is safely within array, since the first and last indices
  // from before are not at the array bounds.
  const auto higher_boundary_index =
      spectrum_squared[boundary_index_back] >
              spectrum_squared[boundary_index_front]
          ? boundary_index_back
          : boundary_index_front;

  const auto lower_boundary_index = higher_boundary_index == boundary_index_back
                                        ? boundary_index_front
                                        : boundary_index_back;

  if (spectrum_squared[higher_boundary_index] > ssqr_max) {
    // this check will also make sure that the index is within the allowed
    // range so no checking needed here.
    const auto f = check_local_maximum(higher_boundary_index, fmin, fmax);
    if (f > 0)
      return std::make_pair(static_cast<std::size_t>(higher_boundary_index), f);
    // std::cout << "maximum check failed" << std::endl;
  }

  if (spectrum_squared[lower_boundary_index] > ssqr_max) {
    // this check will also make sure that the index is within the allowed
    // range so no checking needed here.
    const auto f = check_local_maximum(lower_boundary_index, fmin, fmax);
    if (f > 0)
      return std::make_pair(static_cast<std::size_t>(lower_boundary_index), f);
    // std::cout << "minimum check failed" << std::endl;
  }

  if (index_at_maximum > 0) {
    const auto f = check_local_maximum(index_at_maximum, fmin, fmax);
    if (f > 0)
      return std::make_pair(static_cast<std::size_t>(index_at_maximum), f);
  }
  return std::make_pair(std::size_t{0}, float{0});
}

std::optional<Harmonic>
HarmonicFinder::find_initial_harmonic(const float base_frequency) const {
  return find_initial_harmonic_impl<Harmonic>(base_frequency);
}

std::optional<HarmonicFinder::DetailedHarmonic>
HarmonicFinder::find_initial_harmonic_detailed(
    const float base_frequency) const {
  return find_initial_harmonic_impl<DetailedHarmonic>(base_frequency);
}

float HarmonicFinder::compute_rating(
    std::span<const Harmonic> harmonics) const {
  return compute_rating_impl(harmonics);
}

float HarmonicFinder::compute_rating(
    std::span<const DetailedHarmonic> harmonics) const {
  return compute_rating_impl(harmonics);
}

float HarmonicFinder::global_maximum_frequency() const {
  return _global_maximum_frequency;
}

float HarmonicFinder::peak_to_noise_ratio(const float peak_index_float,
                                          const float mean_radius) const {
  if (spectrum_squared.empty())
    return 0;

  //--------------------------------------------------
  // Odd  number in range, noise is computed based
  // on all values but the value at the center
  //   in the example below it is i_right, but could
  //   also be i_left.
  //--------------------------------------------------
  //                acc_peak
  //                   |
  //                   | x
  //                   |/ \
  //                   /   \
  //                  /|    \
  //     noise_min   / |     \   noise_max
  //         |      /  |      \      |
  //   x-----x-----x   |       x-----x-----x
  //    |<---- r ----->|<---- r ----->|
  //
  //    |<---- 5 values included ---->|
  //
  //
  //--------------------------------------------------
  // Even number in range, noise is computed based
  // on all values but the two values at the center
  //--------------------------------------------------
  //                     acc_peak
  //                        |
  //                        | __x
  //                     x--|   \
  //                    /   |    \
  //                   /    |    \
  //                  /     |     \
  //     noise_min   /      |      \   noise_max
  //         |      /       |       \      |
  //   x-----x-----x        |        x-----x-----x
  //        |<----- r ----->|<----- r ----->|
  //
  //        |<---- 6 values included ------>|

  const auto df_inv = float{1} / df;

  const auto noise_begin =
      static_cast<std::int64_t>(std::ceil(peak_index_float - mean_radius));
  const auto noise_end =
      static_cast<std::int64_t>(std::floor(peak_index_float + mean_radius)) + 1;

  const auto num_range = noise_end - noise_begin;
  const auto num_noise_half = (num_range - 1) / 2;

  const auto noise_left_0 = std::max(noise_begin, std::int64_t{0});
  const auto noise_left_1 =
      std::min(noise_begin + num_noise_half,
               static_cast<std::int64_t>(spectrum_squared.size()));

  const auto noise_right_0 =
      std::max(noise_end - num_noise_half, std::int64_t{0});
  const auto noise_right_1 =
      std::min(noise_end, static_cast<std::int64_t>(spectrum_squared.size()));

  float peak{0};
  // note that idx_pk1 and idx_pk2 can be the the same
  const auto idx_pk1 = noise_begin + num_noise_half;
  const auto idx_pk2 = noise_end - num_noise_half - 1;

  if (idx_pk1 >= 0 && idx_pk1 < spectrum_squared.size())
    peak = spectrum_squared[idx_pk1];
  if (idx_pk2 >= 0 && idx_pk2 < spectrum_squared.size())
    peak = std::max(peak, spectrum_squared[idx_pk2]);

  if (peak == 0)
    return 0;

  float sum{0};
  for (std::int64_t i = noise_left_0; i < noise_left_1; ++i) {
    sum += spectrum_squared[i];
  }
  for (std::int64_t i = noise_right_0; i < noise_right_1; ++i) {
    sum += spectrum_squared[i];
  }

  const auto num_noise_actual =
      noise_left_1 - noise_left_0 + noise_right_1 - noise_right_0;

  // happens e.g. when peak is outside the spectrum_squared range
  if (num_noise_actual == 0)
    return 0;

  if (sum == 0)
    return std::numeric_limits<float>::max();

  return static_cast<float>(num_noise_actual) * peak / sum;
}

template <typename H>
float HarmonicFinder::compute_rating_impl(std::span<const H> harmonics) const {
  if (harmonics.empty())
    return 0;
  constexpr auto EXPONENT = static_cast<float>(0.4);
  constexpr auto ADDITIONAL_CONTRIBUTION = static_cast<float>(0.05);

  float harmonic_sum{0};
  float frequency_sum{0};
  float amp_max{0};

  for (std::size_t i = 0; i < harmonics.size(); ++i) {
    const auto &h = harmonics[i];
    if constexpr (std::is_same_v<H, DetailedHarmonic>) {
      if (h.failed_reason != FailedReason::Success)
        continue;
    }
    const auto amp_sqr = spectrum_squared[h.spectrum_index];
    harmonic_sum += std::pow(amp_sqr, static_cast<float>(0.25));
    amp_max = std::max(amp_max, amp_sqr);
    frequency_sum += h.frequency / h.harmonic_number;
  }
  harmonic_sum += harmonics.size() *
                  std::pow(amp_max, static_cast<float>(0.25)) *
                  ADDITIONAL_CONTRIBUTION;
  return std::pow(frequency_sum / harmonics.size(), EXPONENT) * harmonic_sum;
}

} // namespace pitchfinder
