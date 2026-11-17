#include <fstream>
#include <gtest/gtest.h>

#include "pitchfinder/windowing.h"

namespace {}

TEST(Windowing, Rectangular) {
  std::size_t s = 256;
  std::vector<float> window(s);

  pitchfinder::set_window(pitchfinder::Window::Rectangular, window);

  for (auto v : window)
    EXPECT_NEAR(v, 1, 1e-12);
}

TEST(Windowing, Plot) {

  std::size_t s = 256;

  std::array types{pitchfinder::Window::Rectangular,
                   pitchfinder::Window::Blackman, pitchfinder::Window::Hann,
                   pitchfinder::Window::Welch};

  std::map<pitchfinder::Window, std::vector<float>> windows;

  for (auto t : types) {
    windows[t].resize(s);
    pitchfinder::set_window(t, windows[t]);
  }

  std::ofstream f("windowing_functions.dat");
  f << "#";
  for (auto t : types) {
    f << " " << pitchfinder::window_to_name(t);
  }
  f << std::endl;
  for (std::size_t i = 0; i < s; ++i) {
    for (auto t : types) {
      f << " " << windows[t][i];
    }
    f << std::endl;
  }
}
