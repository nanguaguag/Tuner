#ifndef PITCHFINDER_WINDOWING_HPP
#define PITCHFINDER_WINDOWING_HPP

#include <cmath>
#include <numbers>
#include <span>
#include <string>

namespace pitchfinder {

enum class Window { Rectangular, Blackman, Hann, Welch };

std::string window_to_name(Window window);
Window window_from_name(const std::string &window);

/** Blackman window.
 * @param size Window size.
 * @param index Index in window.
 * @return Window weight.
 */
template <typename T>
T blackman_window_weight(const std::size_t size, const std::size_t index) {
  const auto i_f = static_cast<T>(index);
  const auto m_f = static_cast<T>(size);
  static constexpr auto pi2 = T{2} * std::numbers::pi_v<T>;
  static constexpr auto pi4 = T{4} * std::numbers::pi_v<T>;
  return static_cast<T>(0.42) -
         static_cast<T>(0.5) * std::cos((pi2 * i_f) / m_f) +
         static_cast<T>(0.08) * std::cos((pi4 * i_f) / m_f);
}

/** Hann window.
 * @param size Window size.
 * @param index Index in window.
 * @return Window weight.
 */
template <typename T>
T hann_window_weight(const std::size_t size, const std::size_t index) {
  const auto i_f = static_cast<T>(index);
  const auto m_f = static_cast<T>(size);
  static constexpr auto pi2 = T{2} * std::numbers::pi_v<T>;
  return static_cast<T>(0.5) -
         static_cast<T>(0.5) * std::cos((pi2 * i_f) / m_f);
}

/** Welch window.
 * @param size Window size.
 * @param index Index in window.
 * @return Window weight.
 */
template <typename T>
T welch_window_weight(const std::size_t size, const std::size_t index) {
  const auto i_f = static_cast<T>(index);
  const auto m_f = static_cast<T>(size);
  const auto f = (2 * i_f - m_f) / m_f;
  return 1 - f * f;
}

/** Set windowing function.
 * @param window_type Windowing function type.
 + @param window Window. Size defines the window size.
 */
void set_window(Window window_type, std::span<float> window);

} // namespace pitchfinder

#endif
