#ifndef PITCHFINDER_HARMONIC_PREDICTOR_H
#define PITCHFINDER_HARMONIC_PREDICTOR_H

namespace pitchfinder {

/** Predict frequency of a given harmonic, based on previous harmonics.
 * This class uses the function
 *    frequency = f1 * harmonic * (1 + beta * harmonic)
 * which is the same as
 *    frequency = f1 * harmonic + alpha * harmonic**2
 * (with alpha = beta * f1) as modelling function and uses a least squares fit
 * on previous information to predict new harmonics.
 */
class HarmonicPredictor {
public:
  /** Add new harmonic to the modelling function.
   * @param harmonic_number Harmonic number.
   * @param frequency Frequency of harmonic.
   */
  void add(int harmonic_number, float frequency);

  /** Predict frequency of a given harmonic.
   * @param harmonic_number harmonic number.
   * @return Predicted frequency.
   */
  [[nodiscard]] float predict(int harmonic_number) const;

  /** Reset predictor. */
  void clear();

private:
  /** Sum of frequency * harmonicNumber */
  float sum_fh{0};
  /** Sum of frequency * harmonicNumber**2 */
  float sum_fh2{0};
  /** Sum of harmonicNumber**2 */
  float sum_h2{0};
  /** Sum of harmonicNumber**3 */
  float sum_h3{0};
  /** Sum of harmonicNumber**4 */
  float sum_h4{0};
  /** Alpha factor of modelling function */
  float alpha{0};
  /** Beta factor of modelling function */
  float beta{0};
  /** Base frequency of modelling function */
  float f1{0};
};

} // namespace pitchfinder

#endif
