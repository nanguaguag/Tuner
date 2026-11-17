#ifndef PITCHFINDER_PY_SPECTRUM_H
#define PITCHFINDER_PY_SPECTRUM_H

#include "py_array_helper.h"

#include "pitchfinder/r2fft.h"

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/complex.h>

#include <complex>
#include <span>
#include <vector>

inline void py_spectrum(nanobind::module_ &m) {
  namespace nb = nanobind;
  using namespace nb::literals;
  m.def(
      "spectrum",
      [](const nb::ndarray<const float, nb::any_contig, nb::ndim<1>> signal) {
        const auto n = signal.size();
        std::span<const float> s(signal.data(), n);
        r2fft::RFFT<float> fft(n, r2fft::Invariant::Amplitude);
        std::vector<std::complex<float>> spectrum(n + 1);
        fft.fft(s, spectrum);
        return move_vector_into_ndarray(spectrum);
      },
      "signal"_a,
      "Compute frequency spectrum of a signal\n"
      "Args:\n"
      "- signal: Signal from which the spectrum is needed\n"
      "Return: Complex spectrum of signal (scaling is to match amplitudes).");
}

#endif
