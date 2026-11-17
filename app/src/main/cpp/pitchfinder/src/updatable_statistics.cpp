#include "pitchfinder/updatable_statistics.h"

#include <cmath>

namespace pitchfinder {

float UpdatableStatistics::mean() const { return _mean; }

float UpdatableStatistics::variance() const {
  return weight_sum == 0 ? 0 : _s / weight_sum;
}

float UpdatableStatistics::stddev() const { return std::sqrt(variance()); }

void UpdatableStatistics::clear() {
  weight_sum = 0;
  _s = 0;
  _mean = 0;
}

void UpdatableStatistics::update(const float value, const float weight) {
  weight_sum += weight;
  const auto meanOld = _mean;
  _mean = meanOld + (weight / weight_sum) * (value - meanOld);
  _s += weight * (value - meanOld) * (value - _mean);
}

} // namespace pitchfinder
