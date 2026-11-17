#ifndef PITCHFINDER_PY_AUTOCORRELATION_H
#define PITCHFINDER_PY_AUTOCORRELATION_H

#include "py_array_helper.h"

#include "pitchfinder/autocorrelation.h"
#include "pitchfinder/r2fft.h"

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>

#include <span>

inline void py_autocorrelation(nanobind::module_ &m) {
  namespace nb = nanobind;
  using namespace nb::literals;
  m.def(
      "autocorrelation",
      [](const nb::ndarray<const float, nb::any_contig, nb::ndim<1>> signal) {
        const auto n = signal.size();
        std::span<const float> s(signal.data(), n);
        r2fft::RFFT<float> fft(2 * n, r2fft::Invariant::Amplitude);
        std::vector<float> result(2 * n);
        std::vector<std::complex<float>> spectrum(n + 1);
        pitchfinder::autocorrelate(s, spectrum, result, fft);
        result.resize(n);
        return move_vector_into_ndarray(result);
      },
      "signal"_a,
      "Compute autocorrelation of a signal\n"
      "Args:\n"
      "- signal: Signal from which the autocorrelation is needed\n"
      "Return: Autocorrelation of signal");
}

#endif
