#include "pitchfinder/harmonic_finder.h"
#include <gtest/gtest.h>

class HarmonicFinderTest : public pitchfinder::HarmonicFinder,
                           public testing::Test {
protected:
  void SetUp() override {}

  std::vector<std::complex<float>> _spectrum;
  std::vector<std::complex<float>> _spectrum_previous;
  std::vector<std::complex<float>> _spectrum_squared;
};

TEST_F(HarmonicFinderTest, CheckPeakToNoise) {}
