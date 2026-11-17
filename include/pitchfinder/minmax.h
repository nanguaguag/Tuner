#ifndef PITCHFINDER_MINMAX_H
#define PITCHFINDER_MINMAX_H

#include <cstddef>

namespace pitchfinder {

/** Find first local minimum.
 * This function defines a local minimum such that a value must be smaller than
 * all neighbouring values up to a maximum distance, which is called Radius.
 * Example: Given index i and Radius = 2, then the value at i is a local minimum
 * if it is smaller than the values at i-2, i-1, i+1 and i+2.
 * The values at the boundaries (first and last Radius values) are ignored
 * to be candidates for a local minimum.
 * @note There might be more reliable implementations e.g. when the minimum
 * contains two values which are equal, but for the purposes here, we keep it
 * simple.
 * @tparam Radius Number of neighboring values to which the minimum is compared.
 * @tparam C Container type. Must provide .size(), and accessible via
 * operator[].
 * @param data Array with values. If this is smaller than 2*Radius +1, this
 * function won't return anything.
 * @return First local minimum found. 0 if no value is found.
 */
template <std::size_t Radius, typename C>
std::size_t find_first_local_minimum(const C &data) {
  static_assert(Radius > 0, "Radius must be larger 0");
  if (data.size() <= 2 * Radius)
    return 0;

  for (std::size_t i = Radius; i < data.size() - Radius; ++i) {
    if constexpr (Radius == 1) {
      if (data[i] < data[i - 1] && data[i] < data[i + 1])
        return i;
    } else if constexpr (Radius == 2) {
      if (data[i] < data[i - 1] && data[i] < data[i - 2] &&
          data[i] < data[i + 1] && data[i] < data[i + 2])
        return i;
    } else {
      bool is_minimum = true;
      for (std::size_t j = 1; j <= Radius; ++j) {
        if (data[i + j] <= data[i] || data[i - j] <= data[i]) {
          is_minimum = false;
          break;
        }
      }
      if (is_minimum)
        return i;
    }
  }

  return 0;
}

} // namespace pitchfinder

#endif
