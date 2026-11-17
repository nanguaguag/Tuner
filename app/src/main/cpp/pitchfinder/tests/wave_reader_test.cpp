#include <cstdint>
#include <gtest/gtest.h>

#include "pitchfinder/wave_reader.h"

#include <fstream>
#include <iomanip>
#include <limits>

TEST(WaveReader, Read) {
  std::string filename = "sinewave.wav";

  auto s = pitchfinder::read_wave(filename);
  EXPECT_EQ(s.sample_rate, 48000);

  std::ofstream out("writewav.txt");
  for (std::size_t i = 0; i < s.samples.size(); ++i) {
    out << std::scientific << std::setprecision(8)
        << i / static_cast<float>(s.sample_rate) << " " << s.samples[i]
        << std::endl;
  }
}
