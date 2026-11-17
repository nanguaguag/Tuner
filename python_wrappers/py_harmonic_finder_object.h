#ifndef PY_HARMONIC_FINDER_OBJECT_H
#define PY_HARMONIC_FINDER_OBJECT_H

#include "pitchfinder/harmonic_finder.h"
#include "pitchfinder/pitch_finder.h"

#include <complex>
#include <memory>
#include <vector>

struct PyHarmonicFinder {
  std::vector<std::complex<float>> spectrum;
  std::vector<float> spectrum_squared;
  std::vector<std::complex<float>> spectrum_previous;
  // can be used to hold memory instead of vectors above
  std::shared_ptr<const pitchfinder::PitchFinder::Result> result;
  std::shared_ptr<const pitchfinder::PitchFinder::Result> result_prev;
  pitchfinder::HarmonicFinder finder;
};

#endif
