#ifndef PITCHFINDER_UPDATABLE_STATISTICS_H
#define PITCHFINDER_UPDATABLE_STATISTICS_H

namespace pitchfinder {

/** Class for computing online mean and variance.
 * This use weighted incremental algorithm of Welford, see
 *  https://en.wikipedia.org/wiki/Algorithms_for_calculating_variance
 * Usage:
 *   1. Create class, and call "update()" with all values which should
 * contribute to mean and variance.
 *   2. Obtain mean, variance, standard_deviation at any time you need the
 * values, by the methods "get_mean()", get_variance(),
 * get_standard_deviation().
 */
class UpdatableStatistics {
public:
  /** Current mean value. */
  [[nodiscard]] float mean() const;

  /** Current variance. */
  [[nodiscard]] float variance() const;

  /** Current standard deviation. */
  [[nodiscard]] float stddev() const;

  /** Reset to zero. */
  void clear();

  /** Update the class with an additional value together with a weight.
   * @param value Value which should be considered in mean and variance.
   * @param weight Weight for weighted mean and variance.
   */
  void update(float value, float weight);

private:
  /** Current mean value. */
  float _mean{0};
  /** Intermediate value needed for variance. */
  float _s{0};
  /** Current sum of weights. */
  float weight_sum{0};
};

} // namespace pitchfinder

#endif
