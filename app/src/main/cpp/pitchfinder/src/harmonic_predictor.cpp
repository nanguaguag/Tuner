#include "pitchfinder/harmonic_predictor.h"

namespace pitchfinder {

void HarmonicPredictor::add(int harmonic_number, float frequency) {
  const auto h_sqr = harmonic_number * harmonic_number;
  const auto h_cub = harmonic_number * h_sqr;
  const auto h_quad = h_sqr * h_sqr;

  sum_fh += frequency * static_cast<float>(harmonic_number);
  sum_fh2 += frequency * static_cast<float>(h_sqr);
  sum_h2 += static_cast<float>(h_sqr);
  sum_h3 += static_cast<float>(h_cub);
  sum_h4 += static_cast<float>(h_quad);
  if (f1 == 0) {
    f1 = frequency / static_cast<float>(harmonic_number);
  } else {
    alpha = (sum_fh2 * sum_h2 - sum_fh * sum_h3) /
            (sum_h4 * sum_h2 - sum_h3 * sum_h3);
    f1 = (sum_fh - alpha * sum_h3) / sum_h2;
    // in case that f1 == 0 we have purely quadratic behavior, where the
    // best match is to simply return constantly 0.
    beta = f1 == 0 ? 0 : alpha / f1;
  }
}

float HarmonicPredictor::predict(int harmonic_number) const {
  return f1 * static_cast<float>(harmonic_number) *
         (1 + beta * static_cast<float>(harmonic_number));
}

void HarmonicPredictor::clear() {
  sum_fh = 0;
  sum_fh2 = 0;
  sum_h2 = 0;
  sum_h3 = 0;
  sum_h4 = 0;
  alpha = 0;
  beta = 0;
  f1 = 0;
}

} // namespace pitchfinder
