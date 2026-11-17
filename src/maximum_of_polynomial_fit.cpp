#include "pitchfinder/maximum_of_polynomial_fit.h"

namespace pitchfinder {
namespace {
constexpr float half = float{1} / float{2};
constexpr float minus_half = -float{1} / float{2};
} // namespace

std::pair<float, float> compute_extremum_of_polynomial_fit(const float y0,
                                                           const float y1,
                                                           const float y2,
                                                           const float t1,
                                                           const float dt) {
  const auto ry0 = y0 - y1;
  const auto ry2 = y2 - y1;

  // points are on a straight line
  if (ry0 == -ry2)
    return {t1, y1};

  const auto a = ry2 + ry0;
  const auto b = ry2 - ry0;
  const auto trel = minus_half * b / a;

  return {dt * trel + t1, half * trel * (a * trel + b) + y1};
}

std::pair<float, float>
compute_extremum_of_polynomial_fit(std::span<const float> data,
                                   const std::size_t center_index) {
  if (center_index == 0 || center_index == data.size() - 1 || data.size() < 3)
    return {center_index, data[center_index]};
  const auto y0 = data[center_index - 1];
  const auto y1 = data[center_index];
  const auto y2 = data[center_index + 1];

  const auto ry0 = y0 - y1;
  const auto ry2 = y2 - y1;

  // points are on a straight line
  if (ry0 == -ry2)
    return {center_index, y1};

  const auto a = ry2 + ry0;
  const auto b = ry2 - ry0;
  const auto trel = minus_half * b / a;

  return {static_cast<float>(center_index) + trel,
          half * trel * (a * trel + b) + y1};
}

// ry0 = 0
// a = ry2, b= ry2, trel = -0.5
// 0.5 * -0.5 * (ry2 * 0.5 + ry2) = -0.25 * ry2 * 1.5 = -0.325 * ry2

} // namespace pitchfinder
