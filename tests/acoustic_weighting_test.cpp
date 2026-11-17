#include <cmath>
#include <gtest/gtest.h>

#include "pitchfinder/acoustic_weighting.h"

#include <fstream>
#include <iomanip>

TEST(AcousticWeighting, AWeightingRef) {
  float amp = 128;
  float amp1000 = pitchfinder::apply_a_weighting_to_amplitude(amp, 1000);
  EXPECT_NEAR(amp1000, amp, 1e-6);
}

TEST(AcousticWeighting, AWeightingPlot) {
  float amp{1};
  std::ofstream out("aweighting.txt");

  for (float f = 20; f < 20000; f += 1)
    out << std::scientific << std::setprecision(8) << f << " "
        << 20 * std::log10(pitchfinder::apply_a_weighting_to_amplitude(amp, f))
        << std::endl;
}
