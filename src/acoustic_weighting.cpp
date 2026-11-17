#include "pitchfinder/acoustic_weighting.h"

#include <cmath>

namespace pitchfinder {

namespace {
constexpr float sqr(const float x) { return x * x; }

constexpr auto c1 = static_cast<float>(12194);
constexpr auto c1_sqr = sqr(c1);
constexpr auto c2_sqr = sqr(static_cast<float>(20.6));
constexpr auto c3_sqr = sqr(static_cast<float>(107.7));
constexpr auto c4_sqr = sqr(static_cast<float>(737.9));

float ra(const float frequency) {
  const auto fsqr = sqr(frequency);
  return (c1_sqr * sqr(fsqr)) /
         ((fsqr + c2_sqr) * std::sqrt((fsqr + c3_sqr) * (fsqr + c4_sqr)) *
          (fsqr + c1_sqr));
}

const auto ra1000inv = float{1} / ra(static_cast<float>(1000));

} // namespace

float apply_a_weighting_to_amplitude(const float amplitude,
                                     const float frequency) {
  return amplitude * ra(frequency) * ra1000inv;
}

} // namespace pitchfinder
