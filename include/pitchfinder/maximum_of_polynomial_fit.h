#ifndef PITCHFINDER_MAXIMUM_OF_POLYNOMIAL_FIT_H
#define PITCHFINDER_MAXIMUM_OF_POLYNOMIAL_FIT_H

#include <span>
#include <utility>

namespace pitchfinder {
std::pair<float, float> compute_extremum_of_polynomial_fit(float y0, float y1,
                                                           float y2, float t1,
                                                           float dt);

std::pair<float, float>
compute_extremum_of_polynomial_fit(std::span<const float> data,
                                   std::size_t center_index);
} // namespace pitchfinder
#endif
