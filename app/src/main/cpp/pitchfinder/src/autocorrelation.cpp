#include "pitchfinder/autocorrelation.h"

#include <algorithm>
#include <cassert>
#include <iostream>

namespace pitchfinder {

template <typename TOut, typename TIn>
static std::span<TOut> span_cast(std::span<TIn> c) {
  return std::span<TOut>(reinterpret_cast<TOut *>(c.data()),
                         reinterpret_cast<TOut *>(c.data() + c.size()));
}

void autocorrelate(std::span<const float> input,
                   std::span<std::complex<float>> spectrum,
                   std::span<float> autocorrelation,
                   const r2fft::RFFT<float> &fft) {
  assert(spectrum.size() == input.size() + 1);
  assert(fft.size() == 2 * input.size());
  assert(autocorrelation.size() == 2 * input.size());
  // scale such, that in the end we obtain a correctly normalized correlation

  auto spectrum_in = span_cast<float>(spectrum);
  std::ranges::copy(input, spectrum_in.begin());
  std::ranges::fill(spectrum_in.subspan(input.size()), 0);

  fft.fft(spectrum_in.first(2 * input.size()), spectrum);
  auto autocorrelation_in = span_cast<std::complex<float>>(autocorrelation);
  autocorrelation_in[0] = {spectrum.front().real() * spectrum.front().real(),
                           spectrum.back().real() * spectrum.back().real()};

  std::ranges::transform(spectrum.subspan(1, spectrum.size() - 2),
                         autocorrelation_in.subspan(1).begin(), [](auto &v) {
                           return v.real() * v.real() + v.imag() * v.imag();
                         });
  fft.ifft(autocorrelation_in, autocorrelation);
  if (autocorrelation.empty() || autocorrelation.front() == 0.0)
    return;

  const auto f = 1.0 / autocorrelation[0];
  std::ranges::transform(autocorrelation, autocorrelation.begin(),
                         [f](auto v) { return f * v; });
}

float autocorrelation_compensate_loss(const std::size_t index,
                                      const std::size_t num_input,
                                      const float value) {
  return (static_cast<float>(num_input) * value) /
         static_cast<float>(num_input - index);
}

float autocorrelation_compensate_loss(const std::size_t index,
                                      const std::size_t num_input,
                                      const float compensation,
                                      const float value) {
  return value *
         (1 - compensation * (1 - static_cast<float>(num_input) /
                                      static_cast<float>(num_input - index)));
}

} // namespace pitchfinder
