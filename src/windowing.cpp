#include "pitchfinder/windowing.h"

#include <algorithm>
#include <format>
#include <stdexcept>

namespace pitchfinder {

std::string window_to_name(const Window window) {
  switch (window) {
  case Window::Rectangular:
    return "rectangular";
  case Window::Blackman:
    return "blackman";
  case Window::Hann:
    return "hann";
  case Window::Welch:
    return "welch";
  }
  return "";
}

Window window_from_name(const std::string &window) {
  if (window == "rectangular")
    return Window::Rectangular;
  else if (window == "blackman")
    return Window::Blackman;
  else if (window == "hann")
    return Window::Hann;
  else if (window == "welch")
    return Window::Welch;
  throw std::runtime_error(
      std::format("Unknown windowing function name: \"{}\".", window));
}

void set_window(const Window window_type, std::span<float> window) {
  switch (window_type) {
  case Window::Rectangular:
    std::ranges::fill(window, float{1});
    break;
  case Window::Blackman:
    for (std::size_t i = 0; i < window.size(); ++i)
      window[i] = blackman_window_weight<float>(window.size(), i);
    break;
  case Window::Hann:
    for (std::size_t i = 0; i < window.size(); ++i)
      window[i] = hann_window_weight<float>(window.size(), i);
    break;
  case Window::Welch:
    for (std::size_t i = 0; i < window.size(); ++i)
      window[i] = welch_window_weight<float>(window.size(), i);
    break;
  }
}

} // namespace pitchfinder
