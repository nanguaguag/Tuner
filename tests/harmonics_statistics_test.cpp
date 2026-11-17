#include <gtest/gtest.h>

#include "pitchfinder/harmonic.h"
#include "pitchfinder/harmonics_statistics.h"

TEST(HarmonicsStatistics, Simple) {
  std::vector<float> spec_sqr(100, 1);
  float frequency = 123;
  std::vector<pitchfinder::Harmonic> harmonics{
      {1, frequency, 1},
      {2, 2 * frequency, 1},
      {3, 3 * frequency, 1},
  };

  pitchfinder::HarmonicsStatistics statistics(harmonics, spec_sqr);

  EXPECT_NEAR(statistics.frequency, frequency, 1e-12 * frequency);
  EXPECT_NEAR(statistics.stddev, 0, 1e-12 * frequency);
}

TEST(HarmonicsStatistics, QualitativeAWeighting) {
  std::vector<float> spec_sqr(100, 1);
  std::vector<pitchfinder::Harmonic> harmonics{{1, 400, 1}, {2, 1000, 1}};

  pitchfinder::HarmonicsStatistics statistics(harmonics, spec_sqr);

  const auto dev1 =
      std::abs(statistics.frequency - harmonics[0].base_frequency());
  const auto dev2 =
      std::abs(statistics.frequency - harmonics[1].base_frequency());

  // amp is the same, but we expect the harmonics of second bpf
  // to weight higher, since the A-weighting has less penalty.
  // we add this extra-margin of 25Hz, but this is just a trial
  // and error value.
  EXPECT_GT(dev1, dev2 + 25);

  // alo just trial and error, but should be greater than zero
  EXPECT_GT(statistics.stddev, 20);
}
