#ifndef PITCHFINDER_WAVE_READER_H
#define PITCHFINDER_WAVE_READER_H

#include <string>
#include <vector>

namespace pitchfinder {

struct Samples {
  int sample_rate;
  std::vector<float> samples;
};

Samples read_wave(const std::string &filename);

} // namespace pitchfinder

#endif
