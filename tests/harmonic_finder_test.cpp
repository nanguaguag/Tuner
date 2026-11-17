#include "pitchfinder/harmonic.h"
#include "pitchfinder/harmonic_finder.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <optional>
#include <random>

class HarmonicFinderTest : public pitchfinder::HarmonicFinder,
                           public testing::Test {
protected:
  void prepare_spectra(std::vector<std::complex<float>> &spectrum) {
    _spectrum = spectrum;
    _spectrum_previous.resize(spectrum.size());
    _spectrum_squared.resize(spectrum.size());

    std::ranges::transform(_spectrum, _spectrum_squared.begin(),
                           [](auto c) { return std::norm(c); });
    std::ranges::copy(_spectrum, _spectrum_previous.begin());
  }

  std::vector<std::complex<float>> _spectrum;
  std::vector<std::complex<float>> _spectrum_previous;
  std::vector<float> _spectrum_squared;
};

TEST_F(HarmonicFinderTest, HarmonicCheckIndex) {
  const float fh = 65;

  for (int hci = -20; hci < 50; ++hci) {
    const auto fb = pitchfinder::harmonic_check_index_to_fbase(fh, hci);
    const auto hci_check = pitchfinder::harmonic_check_index(fh, fb);
    EXPECT_EQ(hci, hci_check);
  }
}

TEST_F(HarmonicFinderTest, HarmonicCheckIndexRange) {
  const std::vector<float> fhs = {4,     9,     20,    21,     40,
                                  100,   2000,  10000, 15000,  19999,
                                  20000, 20001, 30000, 100000, 1000000};
  const float fmin = 20;
  const float fmax = 20000;
  for (auto fh : fhs) {
    const auto [hci_min, hci_max] =
        pitchfinder::harmonic_check_index_range(fh, fmin, fmax);
    EXPECT_GE(pitchfinder::harmonic_check_index_to_fbase(fh, hci_min), fmin);
    EXPECT_LT(pitchfinder::harmonic_check_index_to_fbase(fh, hci_min - 1),
              fmin);
    EXPECT_LE(pitchfinder::harmonic_check_index_to_fbase(fh, hci_max), fmax);
    EXPECT_GT(pitchfinder::harmonic_check_index_to_fbase(fh, hci_max + 1),
              fmax);
  }
}

TEST_F(HarmonicFinderTest, PeakToNoise) {
  std::vector<std::complex<float>> s(129, {0});

  std::size_t peak_index_1 = 43;
  float mean_radius_1 = 5.1;
  float mean_radius_2 = 7.1;
  s[peak_index_1] = 1;
  s[peak_index_1 + 6] = 1;
  s[1] = 1;
  s[2] = 1;
  s[127] = 1;
  s[128] = 1;

  const float df{0.1};
  const auto time_shift = float{1} / (float{2} * df);
  const auto fmin = 0;
  const auto fmax = static_cast<float>(s.size()) * df;
  const HarmonicFinder::Paras paras{
      0.05,                         /* allowed_tolerance */
      static_cast<float>(s.size()), /* mean_radius_limit */
      5,                            /* max_gap */
      16,                           /* peak_to_noise_ratio */
      0.001,                        /* relative_threshold */
      {-2, 4}                       /* harmonic_check_range */
  };

  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);

  auto pk = peak_to_noise_ratio(peak_index_1, mean_radius_1);
  EXPECT_GT(pk, 1000);

  // there is now another 1 within the larger mean radius 7.1, so in total there
  // are 14 zeros, and one 1, where the peak is also one, so we still get a
  // peak to noise ratio of ~14 .. so somewhere between 10 and 20
  pk = peak_to_noise_ratio(peak_index_1, mean_radius_2);
  EXPECT_GT(pk, 10);
  EXPECT_LT(pk, 20);

  // if all values are zero, the peak to noise ratio is 0
  pk = peak_to_noise_ratio(100, mean_radius_2);
  EXPECT_EQ(pk, float{0});

  // check boundaries
  pk = peak_to_noise_ratio(1, mean_radius_1);
  EXPECT_GT(pk, 3);
  EXPECT_LT(pk, 20);

  pk = peak_to_noise_ratio(s.size() - 2, mean_radius_1);
  EXPECT_GT(pk, 3);
  EXPECT_LT(pk, 20);
}

TEST_F(HarmonicFinderTest, FindLocalMaximum) {
  std::vector<std::complex<float>> s(129, {0});

  std::size_t peak_index_1 = 43;
  s[peak_index_1] = 10;
  s[peak_index_1 + 1] = 1;

  const float df{0.1};
  // if the time_shift does not fit the frequency, the predicted accurate
  // frequency can deviate so much, that it would be mapped to another
  // frequency. but this works ok
  const auto time_shift = float{7} / (float{8} * df);
  const auto fmin = 0;
  const auto fmax = static_cast<float>(s.size()) * df;
  const HarmonicFinder::Paras paras{
      0.05,                         /* allowed_tolerance */
      static_cast<float>(s.size()), /* mean_radius_limit */
      5,                            /* max_gap */
      16,                           /* peak_to_noise_ratio */
      0.001,                        /* relative_threshold */
      {-2, 4}                       /* harmonic_check_range */
  };

  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);

  const auto freq_peak_1 = frequency(peak_index_1);

  // check with very narrow search radius
  auto [iloc, floc] = find_local_maximum(freq_peak_1 / df, float{0.05});
  EXPECT_EQ(iloc, peak_index_1);
  EXPECT_NEAR(floc, freq_peak_1, float{1e-8} * df);

  // check with wide search radius
  std::tie(iloc, floc) = find_local_maximum(freq_peak_1 / df, float{4});
  EXPECT_EQ(iloc, peak_index_1);
  EXPECT_NEAR(floc, freq_peak_1, float{1e-8} * df);

  // check with peak at wrong position but within search radius
  for (float dev = -3.999; dev < 3.9999; dev += 0.05) {
    std::tie(iloc, floc) = find_local_maximum(freq_peak_1 / df + dev, float{4});
    EXPECT_EQ(iloc, peak_index_1);
    EXPECT_NEAR(floc, freq_peak_1, float{1e-8} * df);
  }

  // check with peak at wrong position outside search radius
  for (float dev = 4.01; dev < 10; dev += 0.2) {
    std::tie(iloc, floc) = find_local_maximum(freq_peak_1 / df - dev, float{4});
    EXPECT_EQ(iloc, 0);
    EXPECT_EQ(floc, float{0});

    std::tie(iloc, floc) = find_local_maximum(freq_peak_1 / df + dev, float{4});
    EXPECT_EQ(iloc, 0);
    EXPECT_EQ(floc, float{0});
  }
}

TEST_F(HarmonicFinderTest, CompleteHarmonicsMinMax) {
  std::vector<std::complex<float>> s(129, {0});

  const std::size_t f_i = 15;
  for (std::size_t i = f_i; i < s.size(); i += f_i) {
    // std::cout << "Adding harmonic " << i / 15 << std::endl;
    s[i] = 1;
  }

  const float df{0.1};
  const auto time_shift = 0; // will skip make freqs accurate
  const float fmin = f_i * 3.5 * df;
  const auto fmax = f_i * 6.5 * df;
  const HarmonicFinder::Paras paras{
      0.05,                         /* allowed_tolerance */
      static_cast<float>(s.size()), /* mean_radius_limit */
      2,                            /* max_gap */
      16,                           /* peak_to_noise_ratio */
      0.001,                        /* relative_threshold */
      {-2, 4}                       /* harmonic_check_range */
  };

  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);

  pitchfinder::Harmonic initial_harmonic{5, df * 5 * f_i, f_i * 5};
  std::vector<pitchfinder::Harmonic> harmonics;
  harmonics.clear();
  complete_harmonics(initial_harmonic, harmonics);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    // limits say, that that there are only harmonics from 4 to 6
    auto it = std::ranges::find_if(
        harmonics, [=](auto &h) { return h.harmonic_number == j + 1; });
    if (j + 1 < 4 || j + 1 > 6) {
      EXPECT_TRUE(it == harmonics.end());
    } else {
      EXPECT_FALSE(it == harmonics.end());
      EXPECT_EQ(it->harmonic_number, j + 1);
      EXPECT_EQ(it->spectrum_index, i);
      EXPECT_EQ(it->frequency, i * df);
    }
  }
}

TEST_F(HarmonicFinderTest, CompleteHarmonicsGap) {
  std::vector<std::complex<float>> s(129, {0});

  const std::size_t f_i = 15;
  for (std::size_t i = f_i; i < s.size(); i += f_i) {
    // std::cout << "Adding harmonic " << i / 15 << std::endl;
    s[i] = 1;
  }

  const float df{0.1};
  const auto time_shift = 0; // will skip make freqs accurate
  const auto fmin = 0;
  const auto fmax = static_cast<float>(s.size()) * df;
  HarmonicFinder::Paras paras{
      0.05,                         /* allowed_tolerance */
      static_cast<float>(s.size()), /* mean_radius_limit */
      5,                            /* max_gap */
      16,                           /* peak_to_noise_ratio */
      0.001,                        /* relative_threshold */
      {-2, 4}                       /* harmonic_check_range */
  };

  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);

  pitchfinder::Harmonic initial_harmonic{3, df * 3 * f_i, f_i * 3};
  std::vector<pitchfinder::Harmonic> harmonics;
  harmonics.clear();
  complete_harmonics(initial_harmonic, harmonics);
  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    EXPECT_EQ(harmonics[j].harmonic_number, j + 1);
    EXPECT_EQ(harmonics[j].spectrum_index, i);
    EXPECT_EQ(harmonics[j].frequency, i * df);
  }

  // gap at harmonic 5
  s[5 * f_i] = 0;
  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);
  harmonics.clear();
  complete_harmonics(initial_harmonic, harmonics);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    // we removed harmonic 5, so it should never occur
    auto it = std::ranges::find_if(
        harmonics, [=](auto &h) { return h.harmonic_number == j + 1; });
    if (j + 1 == 5) {
      EXPECT_TRUE(it == harmonics.end());
    } else {
      EXPECT_FALSE(it == harmonics.end());
      EXPECT_EQ(it->harmonic_number, j + 1);
      EXPECT_EQ(it->spectrum_index, i);
      EXPECT_EQ(it->frequency, i * df);
    }
  }

  // gap at harmonic 5 and 6 (5 was already set before)
  s[6 * f_i] = 0;
  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);
  harmonics.clear();
  complete_harmonics(initial_harmonic, harmonics);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    // we removed harmonics 5, 6, so it should never occur
    auto it = std::ranges::find_if(
        harmonics, [=](auto &h) { return h.harmonic_number == j + 1; });
    if (j + 1 == 5 || j + 1 == 6) {
      EXPECT_TRUE(it == harmonics.end());
    } else {
      EXPECT_FALSE(it == harmonics.end());
      EXPECT_EQ(it->harmonic_number, j + 1);
      EXPECT_EQ(it->spectrum_index, i);
      EXPECT_EQ(it->frequency, i * df);
    }
  }

  // gap at harmonic 5 and 6 (already set before)
  // reduce max gap
  // so finder should stop at harmonic 4
  paras.max_gap = 1;
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);
  harmonics.clear();
  complete_harmonics(initial_harmonic, harmonics);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    // we removed harmonics 5, 6, starting from 5, no harmonics are expected
    auto it = std::ranges::find_if(
        harmonics, [=](auto &h) { return h.harmonic_number == j + 1; });

    if (j + 1 >= 5) {
      EXPECT_TRUE(it == harmonics.end());
    } else {
      EXPECT_FALSE(it == harmonics.end());
      EXPECT_EQ(it->harmonic_number, j + 1);
      EXPECT_EQ(it->spectrum_index, i);
      EXPECT_EQ(it->frequency, i * df);
    }
  }

  // gap at harmonic 5 and 6 (already set before)
  // reduced max gap
  // initial harmonic at higher value, so no values smaller than 7 allowed
  pitchfinder::Harmonic initial_harmonic_8{8, df * 8 * f_i, f_i * 8};
  harmonics.clear();
  complete_harmonics(initial_harmonic_8, harmonics);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    // we removed harmonics 5, 6, so below 7 no values are expected
    auto it = std::ranges::find_if(
        harmonics, [=](auto &h) { return h.harmonic_number == j + 1; });
    // std::cout << j + 1 << ", " << (it == harmonics.end()) << std::endl;
    if (j + 1 < 7) {
      EXPECT_TRUE(it == harmonics.end());
    } else {
      EXPECT_FALSE(it == harmonics.end());
      EXPECT_EQ(it->harmonic_number, j + 1);
      EXPECT_EQ(it->spectrum_index, i);
      EXPECT_EQ(it->frequency, i * df);
    }
  }
}

TEST_F(HarmonicFinderTest, CompleteHarmonicsThreshold) {
  std::vector<std::complex<float>> s(129, {0});

  const std::size_t f_i = 15;
  for (std::size_t i = f_i; i < s.size(); i += f_i) {
    // std::cout << "Adding harmonic " << i / 15 << std::endl;
    s[i] = std::sqrt(20.0);
  }

  const float df{0.1};
  const auto time_shift = 0; // will skip make freqs accurate
  const auto fmin = 0;
  const auto fmax = static_cast<float>(s.size()) * df;
  const HarmonicFinder::Paras paras{
      0.05,                         /* allowed_tolerance */
      static_cast<float>(s.size()), /* mean_radius_limit */
      2,                            /* max_gap */
      16,                           /* peak_to_noise_ratio */
      0.1,                          /* relative_threshold */
      {-2, 4}                       /* harmonic_check_range */
  };

  pitchfinder::Harmonic initial_harmonic{3, df * 3 * f_i, f_i * 3};
  std::vector<pitchfinder::Harmonic> harmonics;

  // note that we use square roots since the threshold acts on the squared
  // values reduced value at harmonic 5
  s[5 * f_i] = std::sqrt(3); // still within the threshold
  // much reduced value at harmonic 2
  s[2 * f_i] = std::sqrt(1.5); // smaller than threshold
  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);
  harmonics.clear();
  complete_harmonics(initial_harmonic, harmonics);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    // we removed harmonics 5, 6, so it should never occur
    auto it = std::ranges::find_if(
        harmonics, [=](auto &h) { return h.harmonic_number == j + 1; });
    // std::cout << j + 1 << ", " << (it == harmonics.end()) << std::endl;
    //  peak at harmonic 2 is too small, thus, should be ignored
    if (j + 1 == 2) {
      EXPECT_TRUE(it == harmonics.end());
    } else {
      EXPECT_FALSE(it == harmonics.end());
      EXPECT_EQ(it->harmonic_number, j + 1);
      EXPECT_EQ(it->spectrum_index, i);
      EXPECT_EQ(it->frequency, i * df);
    }
  }
}

TEST_F(HarmonicFinderTest, CompleteHarmonicsNoisy) {
  std::vector<std::complex<float>> s(129, {0});
  std::mt19937 gen(0);
  std::uniform_real_distribution<float> dist(-0.5, 0.5);

  // add a bit of noise, peak finding should stay unaffected
  for (std::size_t i = 0; i < s.size(); ++i)
    s[i] = dist(gen);

  const std::size_t f_i = 15;
  for (std::size_t i = f_i; i < s.size(); i += f_i) {
    // std::cout << "Adding harmonic " << i / 15 << std::endl;
    s[i] = 5;
  }

  const float df{0.1};
  const auto time_shift = 0; // will skip make freqs accurate
  const auto fmin = 0;
  const auto fmax = static_cast<float>(s.size()) * df;
  const HarmonicFinder::Paras paras{
      0.05,                         /* allowed_tolerance */
      static_cast<float>(s.size()), /* mean_radius_limit */
      2,                            /* max_gap */
      16,                           /* peak_to_noise_ratio */
      0.1,                          /* relative_threshold */
      {-2, 4}                       /* harmonic_check_range */
  };

  pitchfinder::Harmonic initial_harmonic{3, df * 3 * f_i, f_i * 3};
  std::vector<pitchfinder::Harmonic> harmonics;

  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);
  harmonics.clear();
  complete_harmonics(initial_harmonic, harmonics);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    EXPECT_EQ(harmonics[j].harmonic_number, j + 1);
    EXPECT_EQ(harmonics[j].spectrum_index, i);
    EXPECT_EQ(harmonics[j].frequency, i * df);
  }
}

TEST_F(HarmonicFinderTest, FindBestMatchingHarmonics) {
  std::vector<std::complex<float>> s(129, {0});

  const std::size_t f_i = 15;
  for (std::size_t i = f_i; i < s.size(); i += f_i) {
    // std::cout << "Adding harmonic " << i / 15 << std::endl;
    s[i] = 1;
  }

  const float df{0.1};
  const auto time_shift = 0; // will skip make freqs accurate
  const float fmin = 2 * df;
  const auto fmax = f_i * 6.5 * df;
  const HarmonicFinder::Paras paras{
      0.05,                         /* allowed_tolerance */
      static_cast<float>(s.size()), /* mean_radius_limit */
      2,                            /* max_gap */
      16,                           /* peak_to_noise_ratio */
      0.001,                        /* relative_threshold */
      {-2, 4}                       /* harmonic_check_range */
  };

  prepare_spectra(s);
  reset(_spectrum, _spectrum_squared, _spectrum_previous, time_shift, df, fmin,
        fmax, paras);

  std::vector<pitchfinder::Harmonic> harmonics;
  harmonics.clear();
  const auto frequency = 3 * f_i * df;
  find_best_matching_harmonics(frequency, harmonics, std::nullopt);

  for (std::size_t i = f_i, j = 0; i < s.size(); i += f_i, ++j) {
    auto it = std::ranges::find_if(
        harmonics, [=](auto &h) { return h.harmonic_number == j + 1; });

    if (j + 1 > 6) {
      EXPECT_TRUE(it == harmonics.end());
    } else {
      EXPECT_FALSE(it == harmonics.end());
      EXPECT_EQ(it->harmonic_number, j + 1);
      EXPECT_EQ(it->spectrum_index, i);
      EXPECT_EQ(it->frequency, i * df);
    }
  }
}
