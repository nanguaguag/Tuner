#ifndef PITCHFINDER_PY_WAVE_READER_H
#define PITCHFINDER_PY_WAVE_READER_H

#include "pitchfinder/wave_reader.h"

#include "py_array_helper.h"

#include <nanobind/nanobind.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/string.h>

#include <utility>

inline void py_wave_reader(nanobind::module_ &m) {
  namespace nb = nanobind;
  using namespace nb::literals;

  m.def(
      "read_wave",
      [](const std::string &filename) {
        auto samples = pitchfinder::read_wave(filename);
        return std::make_pair(samples.sample_rate,
                              move_vector_into_ndarray(samples.samples));
      },
      "filename"_a,
      "Read wave file.\n"
      "Note that this will convert the wave file to mono track and single "
      "precision floating point.\n"
      "Args:\n"
      "- filename: Filename of wave file.\n"
      "Return: (sample rate, numpy array with samples as single precision "
      "float)");
}

#endif
