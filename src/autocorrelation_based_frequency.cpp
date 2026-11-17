#include "pitchfinder/autocorrelation_based_frequency.h"
#include "pitchfinder/autocorrelation.h"
#include "pitchfinder/maximum_of_polynomial_fit.h"
#include "pitchfinder/minmax.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace pitchfinder {

namespace {
/** Find last index to search in autocorrelation (excluded). */
std::size_t obtain_index_end(const std::size_t num_values, const float dt,
                             const float frequency_min) {
  // last index can not be an maximum
  std::size_t global_index_end = num_values - 1;
  if (frequency_min > 0) {
    const auto index_shift_frequency_min =
        static_cast<std::size_t>(std::ceil(1.0 / (dt * frequency_min)));
    global_index_end = std::min(global_index_end, index_shift_frequency_min);
  }
  return global_index_end;
}

/** Find first index to search in autocorrelation (included). */
std::size_t obtain_index_begin(const std::size_t first_local_minimum_index,
                               const float dt, const float frequency_max) {
  // index 0 makes no sense, since here correlation is 1, index 1
  // makes no sense since it is never a local maximum (index 0 is always higher)
  std::size_t global_index_begin =
      std::max(std::size_t{2}, first_local_minimum_index);
  if (frequency_max > 0) {
    const auto index_shift_frequency_min =
        static_cast<std::size_t>(std::ceil(1.0 / (dt * frequency_max)));
    global_index_begin =
        std::max(global_index_begin, index_shift_frequency_min);
  }
  return global_index_begin;
}

std::pair<float, float>
slope_compensated_maximum(std::span<const float> autocorrelation,
                          const std::size_t center_index) {
  if (center_index == 0 || center_index == autocorrelation.size() - 1 ||
      autocorrelation.size() < 3)
    return {center_index, autocorrelation[center_index]};

  const auto v0c =
      autocorrelation_compensate_loss(center_index - 1, autocorrelation.size(),
                                      autocorrelation[center_index - 1]);
  const auto v1c = autocorrelation_compensate_loss(
      center_index, autocorrelation.size(), autocorrelation[center_index]);
  const auto v2c =
      autocorrelation_compensate_loss(center_index + 1, autocorrelation.size(),
                                      autocorrelation[center_index + 1]);

  return compute_extremum_of_polynomial_fit(
      v0c, v1c, v2c, static_cast<float>(center_index), float{1});
}

std::pair<float, float>
slope_compensated_maximum(std::span<const float> autocorrelation,
                          const std::size_t center_index,
                          const float compensation) {
  if (center_index == 0 || center_index == autocorrelation.size() - 1 ||
      autocorrelation.size() < 3)
    return {center_index, autocorrelation[center_index]};

  const auto v0c = autocorrelation_compensate_loss(
      center_index - 1, autocorrelation.size(), compensation,
      autocorrelation[center_index - 1]);
  const auto v1c = autocorrelation_compensate_loss(
      center_index, autocorrelation.size(), compensation,
      autocorrelation[center_index]);
  const auto v2c = autocorrelation_compensate_loss(
      center_index + 1, autocorrelation.size(), compensation,
      autocorrelation[center_index + 1]);

  return compute_extremum_of_polynomial_fit(
      v0c, v1c, v2c, static_cast<float>(center_index), float{1});
}

} // namespace

std::optional<AutocorrelationBasedPitchResult>
find_autocorrelation_based_pitch(std::span<const float> autocorrelation,
                                 const float dt, const float frequency_min,
                                 const float frequency_max) {

  const auto global_index_end =
      obtain_index_end(autocorrelation.size(), dt, frequency_min);

  const auto first_local_minimum_index =
      find_first_local_minimum<2>(autocorrelation);
  const auto global_index_begin =
      obtain_index_begin(first_local_minimum_index, dt, frequency_max);

  if (global_index_begin >= global_index_end) {
    return std::nullopt;
  }

  // const auto slope_correction = static_cast<float>(0);
  // const auto slope =
  //     slope_correction / static_cast<float>(autocorrelation.size());

  float maximum{0};
  std::size_t maximum_index{0};
  for (std::size_t i = global_index_begin; i < global_index_end; ++i) {
    if (autocorrelation[i] >= autocorrelation[i - 1] &&
        autocorrelation[i] >= autocorrelation[i + 1]) {
      auto [fitted_maximum_index, value_at_maximum] =
          compute_extremum_of_polynomial_fit(autocorrelation, i);

      // const auto slope_factor = float(1) - static_cast<float>(i) * slope;
      // value_at_maximum *= slope_factor;

      if (value_at_maximum > maximum) {
        maximum = value_at_maximum;
        maximum_index = i;
      }
    }
  }

  if (maximum_index == 0)
    return std::nullopt;
  // auto [fitted_maximum_index, value_at_maximum] =
  //     compute_extremum_of_polynomial_fit(autocorrelation, maximum_index);

  auto [fitted_maximum_index_c, value_at_maximum_c] =
      slope_compensated_maximum(autocorrelation, maximum_index);
  // std::cout << "Def: " << fitted_maximum_index << ", " << value_at_maximum
  //           << ", f=" << 1 / (dt * fitted_maximum_index) << std::endl;
  // std::cout << "Slc: " << fitted_maximum_index_c << ", " <<
  // value_at_maximum_c
  //           << ", f=" << 1 / (dt * fitted_maximum_index_c) << std::endl;

  // todo find subharmonics (or find maxima at different slopes)
  return AutocorrelationBasedPitchResult{1 / (dt * fitted_maximum_index_c),
                                         maximum_index, fitted_maximum_index_c,
                                         value_at_maximum_c};
}

// Check maximum:
// - no compensation:
//     ac(i-1) < ac(i) && ac(i+1) < ac(i)
//
// - full compensation:
//     ac(i)_compensated = ac(i) * n / (n-i)
//
//     ac(i-1) * n / (n-(i-1)) < ac(i) * n / (n-i) &&
//     ac(i+1) * n / (n-(i+1)) < ac(i) * n / (n-i)
//   | * (n-i) / n
//  <=> ac(i-1) * (n-i) / (n-i+1) < ac(i) &&
//      ac(i+1) * (n-i) / (n-i-1) < ac(i)
//  <=> ac(i-1) * (n-i) < ac(i) * (n-i+1) &&
//      ac(i+1) * (n-i) < ac(i) * (n-i-1)
//  <=> (ac(i-1) - ac(i)) * (n-i) < ac(i) &&
//      (ac(i+1) - ac(i)) * (n-i) < -ac(i)
//  <=> (ac(i-1) - ac(i)) * (n-i) < ac(i) &&
//      (ac(i) - ac(i+1)) * (n-i) > ac(i)
//
// - partially compensated, with parameter p
//      p = 0 -> no compensation, p = 1 full compensation
//    Compensated value:
//     ac(i)_compensated = ac(i) * (1 - p + p * n / (n-i))
//
//     ac(i-1) * (1 - p + p * n / (n-(i-1)))
//          < ac(i) * (1 - p + p * n / (n-i))    (1)
//       &&
//      ac(i+1) * (1 - p + p * n / (n-(i+1)))
//          < (ac(i) * (1 - p + p * n / (n-i))   (2)
//
//  Simplifying (1):
//      ac(i-1) * (1 - p + p * n / (n-(i-1)))
//    < ac(i) * (1 - p + p * n / (n-i))
//  <=>
//      ac(i-1) * (n-i)   * ((1 - p) * (n-i+1) + p * n)
//    < ac(i)   * (n-i+1) * ((1 - p) * (n-i)   + p * n)
//  <=>
//      ac(i-1) * (n-i)   * ((1 - p) * n + p * n - (i - 1) * (1 - p))
//    < ac(i)   * (n-i+1) * ((1 - p) * n + p * n -  i      * (1 - p))
//  <=>
//      ac(i-1) * (n-i)   * (n - (i - 1) * (1 - p))
//    < ac(i)   * (n-i+1) * (n -  i      * (1 - p))
//  <=>
//      ac(i-1) * (n-i)   * (1 - (i - 1) * (1 - p) / n)
//    < ac(i)   * (n-i+1) * (1 -  i      * (1 - p) / n)
//  <=>
//      ac(i-1) * (n-i)   * (1 - i * (1 - p) / n + (1 - p) / n)
//    < ac(i)   * (n-i+1) * (1 - i * (1 - p) / n)
//
//  Simplifying (2):
//      ac(i+1) * (1 - p + p * n / (n-(i+1)))
//    < ac(i) * (1 - p + p * n / (n-i))
//  <=>
//      ac(i+1) * (n-i)   * ((1 - p) * (n-i-1) + p * n)
//    < ac(i)   * (n-i-1) * ((1 - p) * (n-i)   + p * n)
//  <=>
//      ac(i+1) * (n-i)   * ((1 - p) * n + p * n - (i + 1) * (1 - p))
//    < ac(i)   * (n-i-1) * ((1 - p) * n + p * n -  i      * (1 - p))
//  <=>
//      ac(i+1) * (n-i)   * (n - (i + 1) * (1 - p))
//    < ac(i)   * (n-i-1) * (n -  i      * (1 - p))
//  <=>
//      ac(i+1) * (n-i)   * (1 - (i + 1) * (1 - p) / n)
//    < ac(i)   * (n-i-1) * (1 -  i      * (1 - p) / n)
//  <=>
//      ac(i+1) * (n-i)   * (1 - i * (1 - p) / n - (1 - p) / n)
//    < ac(i)   * (n-i-1) * (1 - i * (1 - p) / n)
//
// Summarizing again simplified (1) and (2)
//      ac(i-1) * (n-i)   * (1 - i * (1 - p) / n + (1 - p) / n)
//    < ac(i)   * (n-i+1) * (1 - i * (1 - p) / n)
//                 &&
//      ac(i+1) * (n-i)   * (1 - i * (1 - p) / n - (1 - p) / n)
//    < ac(i)   * (n-i-1) * (1 - i * (1 - p) / n)
//  with
//     f1 = (1 - p) / n
//     f2 = n - i
//     f3 = 1 - i * (1 - p) / n) = 1 - i * f1
//     f4 = f1 * f2
//     f5 = f2 * f3
//
//    ac(i-1) * f2 * (f3 + f1) < ac(i) * (f2+1) * f3 &&
//    ac(i+1) * f2 * (f3 - f1) < ac(i) * (f2-1) * f3
//  <=>
//    ac(i-1) * (f5 + f4) < ac(i) * (f5 + f3) &&
//    ac(i+1) * (f5 - f4) < ac(i) * (f5 - f3)
std::optional<AutocorrelationBasedPitchResult> find_autocorrelation_based_pitch(
    std::span<const float> autocorrelation, const float loss_compensation,
    const float dt, const float frequency_min, const float frequency_max) {

  const auto global_index_end =
      obtain_index_end(autocorrelation.size(), dt, frequency_min);

  const auto first_local_minimum_index =
      find_first_local_minimum<2>(autocorrelation);
  const auto global_index_begin =
      obtain_index_begin(first_local_minimum_index, dt, frequency_max);

  if (global_index_begin >= global_index_end) {
    return std::nullopt;
  }

  const auto f1 = (float{1} - loss_compensation) /
                  static_cast<float>(autocorrelation.size());

  float maximum{0};
  std::size_t maximum_index{0};
  for (std::size_t i = global_index_begin; i < global_index_end; ++i) {
    const auto f2 = static_cast<float>(autocorrelation.size() - i);
    const auto f3 = float{1} - static_cast<float>(i) * f1;
    const auto f4 = f1 * f2;
    const auto f5 = f2 * f3;
    if (autocorrelation[i - 1] * (f5 + f4) < autocorrelation[i] * (f5 + f3) &&
        autocorrelation[i + 1] * (f5 - f4) < autocorrelation[i] * (f5 - f3)) {
      auto [fitted_maximum_index, value_at_maximum] =
          slope_compensated_maximum(autocorrelation, i, loss_compensation);

      if (value_at_maximum > maximum) {
        maximum = value_at_maximum;
        maximum_index = i;
      }
    }
  }

  // for final result, we always use full compensation, otherwise
  // we can get small frequency errors
  auto [fitted_maximum_index_c, value_at_maximum_c] =
      slope_compensated_maximum(autocorrelation, maximum_index);
  // std::cout << "Def: " << fitted_maximum_index << ", " << value_at_maximum
  //           << ", f=" << 1 / (dt * fitted_maximum_index) << std::endl;
  // std::cout << "Slc: " << fitted_maximum_index_c << ", " <<
  // value_at_maximum_c
  //           << ", f=" << 1 / (dt * fitted_maximum_index_c) << std::endl;

  // todo find subharmonics (or find maxima at different slopes)
  return AutocorrelationBasedPitchResult{1 / (dt * fitted_maximum_index_c),
                                         maximum_index, fitted_maximum_index_c,
                                         value_at_maximum_c};
}

// - full loss compensation:
//     ac(i-1) * n / (n-(i-1)) < ac(i) * n / (n-i) &&
//     ac(i+1) * n / (n-(i+1)) < ac(i) * n / (n-i)
//   | * (n-i) / n
//  <=> ac(i-1) * (n-i) / (n-i+1) < ac(i) &&
//      ac(i+1) * (n-i) / (n-i-1) < ac(i)
//  <=> ac(i-1) * (n-i) < ac(i) * (n-i+1) &&
//      ac(i+1) * (n-i) < ac(i) * (n-i-1)
//  <=> (ac(i-1) - ac(i)) * (n-i) < ac(i) &&
//      (ac(i+1) - ac(i)) * (n-i) < -ac(i)
//  <=> (ac(i-1) - ac(i)) * (n-i) < ac(i) &&
//      (ac(i) - ac(i+1)) * (n-i) > ac(i)

std::optional<AutocorrelationBasedPitchResult>
find_similar_autocorrelation_based_pitch(
    std::span<const float> autocorrelation, const float previous_frequency,
    const float dt, const float frequency_min, const float frequency_max,
    const float maximum_relative_frequency_change) {
  if (previous_frequency == 0 || dt == 0 || frequency_max == 0) {
    // std::cout << "invalid input A" << std::endl;
    return std::nullopt;
  }

  const auto search_index_start = static_cast<std::size_t>(
      std::round(float{1} / (previous_frequency * dt)));

  const auto allowed_frequency_min = std::max(
      frequency_min,
      previous_frequency * (float{1} - maximum_relative_frequency_change));
  const auto allowed_frequency_max = std::min(
      frequency_max,
      previous_frequency * (float{1} + maximum_relative_frequency_change));

  const auto index_min = std::max(
      std::size_t{1},
      static_cast<std::size_t>(std::floor(float{1} / (frequency_max * dt))));
  const auto index_max = frequency_min == 0
                             ? autocorrelation.size() - 2
                             : std::min(autocorrelation.size() - 2,
                                        static_cast<std::size_t>(std::ceil(
                                            float{1} / (frequency_min * dt))));

  std::size_t maximum_index = 0;

  // check if we are already at the peak
  {
    const auto i = search_index_start;
    const auto nmi = static_cast<float>(autocorrelation.size() - i);

    // std::cout << "cmp1="
    //           << ((autocorrelation[i - 1] - autocorrelation[i]) * nmi <
    //               autocorrelation[i])
    //           << std::endl;
    //
    // std::cout << "cmp2="
    //           << ((autocorrelation[i] - autocorrelation[i + 1]) * nmi >
    //               autocorrelation[i])
    //           << std::endl;

    // check peak, using full loss compensation
    if ((autocorrelation[i - 1] - autocorrelation[i]) * nmi <
            autocorrelation[i] &&
        (autocorrelation[i] - autocorrelation[i + 1]) * nmi >
            autocorrelation[i]) {
      maximum_index = i;
    }
  }

  // forward search
  if (maximum_index == 0) {
    for (std::size_t i = search_index_start; i <= index_max; ++i) {
      const auto nmi = static_cast<float>(autocorrelation.size() - i);

      // this means a[i+1] < ac[i] with loss compensation
      if ((autocorrelation[i] - autocorrelation[i + 1]) * nmi >
          autocorrelation[i]) {
        if (i != search_index_start)
          maximum_index = i;
        break;
      }
    }
  }

  // backward search
  if (maximum_index == 0) {
    for (std::size_t i = search_index_start; i >= index_min; --i) {
      const auto nmi = static_cast<float>(autocorrelation.size() - i);

      // this means a[i-1] < ac[i] with loss compensation
      if ((autocorrelation[i - 1] - autocorrelation[i]) * nmi <
          autocorrelation[i]) {
        if (i != search_index_start)
          maximum_index = i;
        break;
      }
    }
  }

  if (maximum_index == 0) {
    // std::cout << "no peak found" << std::endl;
    return std::nullopt;
  }

  const auto [fitted_maximum_index_c, value_at_maximum_c] =
      slope_compensated_maximum(autocorrelation, maximum_index);

  const auto frequency = 1 / (dt * fitted_maximum_index_c);
  // even though we set the search bounds very narrowly check again the limits,
  // since bounds were not strict and also the last slope_compensated_maximum
  // can yield values outside
  if (frequency < frequency_min || frequency > frequency_max ||
      std::abs(frequency - previous_frequency) / previous_frequency >
          maximum_relative_frequency_change) {
    // std::cout << "frequency out of bounds, f=" << frequency << std::endl;
    return std::nullopt;
  }
  return AutocorrelationBasedPitchResult{
      frequency, maximum_index, fitted_maximum_index_c, value_at_maximum_c};
}

// float autocorrelation_similarity(std::span<const float> autocorrelation1,
//                                  std::span<const float> autocorrelation2) {
//   if (autocorrelation1.size() != autocorrelation2.size())
//     return 0;
//
//   float coef{0};
//   float sqr1{0};
//   float sqr2{0};
//
//   for (std::size_t i = 0; i < autocorrelation1.size(); ++i) {
//     const auto a1 = autocorrelation1[i];
//     const auto a2 = autocorrelation2[i];
//     sqr1 += a1 * a1;
//     sqr2 += a2 * a2;
//     coef += a1 * a2;
//   }
//
//   if (sqr1 == 0 || sqr2 == 0)
//     return 0;
//   return coef / std::sqrt(sqr1 * sqr2);
// }

} // namespace pitchfinder
