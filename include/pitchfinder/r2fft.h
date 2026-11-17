#ifndef R2FFT_R2FFT_H
#define R2FFT_R2FFT_H

#include <bit>
#include <cassert>
#include <cmath>
#include <complex>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace r2fft {

/** Bit reverse a number.
 * @param value Value which should be bit-reversed.
 * @param num_bits Number of bits which take part of the bit reverse process.
 * @return Bit reversed number.
 */
inline std::size_t bit_reverse(std::size_t value, const std::size_t &num_bits) {
  auto rev = 0;

  for (std::size_t i = 0; i < num_bits; ++i) {
    rev <<= 1;
    rev |= (value & 1);
    value >>= 1;
  }
  return rev;
}

/** What to keep constant over the transform. */
enum class Invariant {
  /** The fft represents the amplitude of the different frequencies. */
  Amplitude,
  /** Keep variance constant.
   * I.e. fulfill Parsevals theorem.
   *   (sum_i |input[i]|**2 == sum_i|fft[i]|**2)
   */
  Energy,
  /** The sum of all samples is stored in the first fft entry.
   * This is e.g. useful for filters, which are normalized to
   * 1 (sum of filter values = 1), since in frequency domain,
   * such that it can directly in the frequency domain for
   * convolution.
   */
  Accumulate
};

/** FFT variant. */
enum class FFTCoreVariant {
  DecimationInTime,
  DecimationInFrequency,
};

/** Class which supports bit-reverting vectors. */
class BitReverter {
public:
  /** Default contructor. */
  BitReverter() {}

  /** Contructor.
   * @param n Number of values to be bit reversed. Must be a power of 2.
   */
  BitReverter(const std::size_t &n) : table(n) {
    const auto num_bits = std::bit_width(n) - 1;
    for (std::size_t i = 0; i < n; ++i) {
      table[i] = bit_reverse(i, num_bits);
    }
  }

  /** Store bit-reversed input in output.
   * @tparam Type stored in span.
   * @param input Input array (size must be == n).
   * @param output Output array (size must be == n).
   */
  template <typename T>
  void operator()(std::span<const T> input, std::span<T> output) const {
    assert(input.size() == table.size());
    assert(output.size() == table.size());
    for (std::size_t i = 0; i < table.size(); ++i) {
      const auto ir = table[i];
      if (i < ir) {
        const auto tmp1 = input[i];
        output[i] = input[ir];
        output[ir] = tmp1;
      } else if (i == ir) {
        output[i] = input[i];
      }
    }
  }

  /** Bit reverse data in-place.
   * @param data Data to be bit-inversed. Size must be n.
   */
  template <typename T> void operator()(std::span<T> data) const {
    assert(data.size() == table.size());
    for (std::size_t i = 0; i < table.size(); ++i) {
      const auto ir = table[i];
      if (i < ir) {
        const auto tmp = data[i];
        data[i] = data[ir];
        data[ir] = tmp;
      }
    }
  }

  const std::size_t &bit_reverse_index(const std::size_t &i) const {
    return table[i];
  }

private:
  /** Bit reverse map. */
  std::vector<std::size_t> table;
};

/** FFT core routines.
 * @tparam T Underlying scalar type which will be processed by fft. Note that
 * this is the type, which is used also by the complex numbers to be
 * transformed, e.g. double or float.
 */
template <typename T> struct FFTCore {
public:
  /** Default constructor. */
  FFTCore() {}
  /** Constructor.
   * @param n Number of complex numbers which will be processed by this fft.
   */
  FFTCore(const std::size_t n, const T scale_fft, const T scale_ifft)
      : size(n), nbits(std::bit_width(size) - 1), twiddle(n / 2),
        scale_fft(scale_fft), scale_ifft(scale_ifft) {

    const auto size_check = 1 << nbits;
    if (size != size_check) {
      throw std::runtime_error("FFT::FFT: size must be power of 2, but " +
                               std::to_string(size) + " given.");
    }

    const auto fac =
        static_cast<T>(-2.0 * std::numbers::pi / static_cast<double>(n));

    for (std::size_t i = 0; i < twiddle.size(); ++i) {
      twiddle[i] = {std::cos(i * fac), std::sin(i * fac)};
    }
  }

  /** FFT kernel, using decimation in time.
   * This expects the input in bit-reversed order and the output will
   * then be ordered.
   * @tparam IsInverse If true, the inverse fft is performed, if false,
   *   the forward fft is performed.
   * @param v Data array to be transformed.
   */
  template <bool IsInverse>
  void fft_kernel_dit(std::span<std::complex<T>> v) const {
    std::size_t stride = std::size_t{1} << (nbits - 1);

    for (std::size_t j = 0; j < size; j += 2) {
      if constexpr (IsInverse) {
        const auto b = scale_ifft * (std::conj(twiddle[0]) * v[j + 1]);
        const auto vj = scale_ifft * v[j];
        v[j] = vj + b;
        v[j + 1] = vj - b;
      } else {
        const auto b = scale_fft * (twiddle[0] * v[j + 1]);
        const auto vj = scale_fft * v[j];
        v[j] = vj + b;
        v[j + 1] = vj - b;
      }
    }

    std::size_t step = 1;
    for (std::size_t stage = 1; stage < nbits; ++stage) {
      step <<= 1;
      stride >>= 1;
      for (std::size_t j = 0; j < size; j += 2 * step) {
        for (std::size_t i = 0; i < step; ++i) {
          if constexpr (IsInverse) {
            const auto b = std::conj(twiddle[i * stride]) * v[i + j + step];
            v[i + j + step] = v[i + j] - b;
            v[i + j] += b;
          } else {
            const auto b = twiddle[i * stride] * v[i + j + step];
            v[i + j + step] = v[i + j] - b;
            v[i + j] += b;
          }
        }
      }
    }
  }

  /** FFT kernel using decimation-in-frequency.
   * This assumes that input is ordered and output will then be in
   * bit-reversed order.
   * @tparam IsInverse If true, the inverse fft is performed, if false,
   *   the forward fft is performed.
   * @param in Data array to be transformed. This is allowed to be the same as
   * `out` to do the fft inplace.
   * @param out Transformation result in bitreversed order.
   */
  template <bool IsInverse>
  void fft_kernel_dif(std::span<const std::complex<T>> in,
                      std::span<std::complex<T>> out) const {
    std::size_t step = size >> 1; // half size

    // stage 1: also contains the copy from in to out
    for (std::size_t j = 0; j < size; j += 2 * step) {
      for (std::size_t i = 0; i < step; ++i) {
        if constexpr (IsInverse) {
          // use temporary such that we allow input == output
          const auto b = in[i + j + step];
          out[i + j + step] = (scale_ifft * std::conj(twiddle[i])) *
                              (in[i + j] - in[i + j + step]);
          out[i + j] = scale_ifft * (in[i + j] + b);
        } else {
          // use temporary such that we allow input == output
          const auto b = in[i + j + step];
          out[i + j + step] =
              (scale_fft * twiddle[i]) * (in[i + j] - in[i + j + step]);
          out[i + j] = scale_fft * (in[i + j] + b);
        }
      }
    }

    std::size_t stride = std::size_t{1};

    // remaining stages
    for (std::size_t stage = 1; stage < nbits; ++stage) {
      step >>= 1;
      stride <<= 1;

      for (std::size_t j = 0; j < size; j += 2 * step) {
        for (std::size_t i = 0; i < step; ++i) {
          if constexpr (IsInverse) {
            const auto b = out[i + j + step];
            out[i + j + step] = std::conj(twiddle[i * stride]) *
                                (out[i + j] - out[i + j + step]);
            out[i + j] += b;
          } else {
            const auto b = out[i + j + step];
            out[i + j + step] =
                twiddle[i * stride] * (out[i + j] - out[i + j + step]);
            out[i + j] += b;
          }
        }
      }
    }
  }

  /** number of complex values which are processed by this fft. */
  std::size_t size;
  /** number of bits to hold indices of the treated arrays.
   * @note This is number of bits required by `size` minus 1.
   */
  std::size_t nbits;
  /** Twiddle factors. */
  std::vector<std::complex<T>> twiddle;

  /** Scaling factor when doing ffts. */
  T scale_fft;
  /** Scaling factor when doing iffts. */
  T scale_ifft;
};

/** FFT for complex numbers.
 * @tparam T Scale type used within complex numbers (std::complex<T>).
 */
template <typename T> class CFFT {
public:
  /** Default constructor. */
  CFFT() {}

  /** Constructor.
   * @param size Number of complex values to be processed.
   * @param invariant What to keep constant during the FFT. In the end this
   * defines the scaling of the input. Invariant::Amplitude means that you will
   * obtain the amplitude of the input signal. Invariant::Energy means that the
   * sum of squared values of input and output is the same (Parsevals theorem).
   */
  CFFT(const std::size_t &size, const Invariant &invariant)
      : core(size, get_scaling_factor_fft(size, invariant),
             get_scaling_factor_ifft(size, invariant)),
        bit_reverter(size) {}

  /** Perform fast Fourier transform.
   * @tparam Variant Underlying way to transform the data. Does not really
   * matter what you choose here. Performance seems similar. Result is the same.
   *  This is just there to test both variants.
   * @param input Input data to be transformed. Size must be as given in
   * constructor.
   * @param output Array where we will store the output. Size must be the same
   * as the input.
   *   Order of frequencies is:
   *      0, 1/T, 2/T, ..., (N/2-1)/T, -N/2/T, -(N/2-1)/T, -(N/2-2)/T, ..., -1/T
   *   Where T is dt*N, and N is the number of complex numbers (i.e. N =
   * size). But you can also use `frequency` or `frequencies` to just the
   * frequencies.
   * The scaling of the result depends on the Invariant used in the constructor.
   * If you use Invariant::Amplitude, the output will contain the amplitude of
   * the input, e.g. if you put in a sine with amplitude 4 at a given frequency,
   * the result will contain this amplitude spread over negative and positive
   * frequency of this value (e.g. 0+2i an 0-2i). In contrast, Invariant::Energy
   * will ensure that the sum of squared input is equal to the sum squared
   * output (Parsevals theorem).
   */
  template <FFTCoreVariant Variant = FFTCoreVariant::DecimationInTime>
  void fft(std::span<const std::complex<T>> input,
           std::span<std::complex<T>> output) const {
    assert(input.size() == core.size);
    assert(output.size() == core.size);
    if constexpr (Variant == FFTCoreVariant::DecimationInTime) {
      bit_reverter(input, output);
      core.template fft_kernel_dit<false>(output);
    } else {
      core.template fft_kernel_dif<false>(input, output);
      bit_reverter(output);
    }
  }

  /** Perform inverse fast Fourier transform for complex numbers.
   * @tparam Variant Underlying way to transform the data. Does not really
   * matter what you choose here. Performance seems similar. Result is the same.
   *  This is just there to test both variants.
   * @param input Input data to be transformed. Size must be as given in
   * the constructor. Expected order of corresponding frequencies is:
   * 0, 1/T, 2/T, ..., (N/2-1)/T, -N/2/T, -(N/2-1)/T, -(N/2-2)/T, ..., -1/T
   * where T is dt*N, and N is the number of complex numbers (i.e. N = size).
   * @param output Array where we will store the output. Size must be the same
   * as the input. The scaling is such, that if you do the ifft of the fft
   * you will recover the original signal.
   */
  template <FFTCoreVariant Variant = FFTCoreVariant::DecimationInTime>
  void ifft(std::span<const std::complex<T>> input,
            std::span<std::complex<T>> output) const {
    assert(input.size() == core.size);
    assert(output.size() == core.size);

    if constexpr (Variant == FFTCoreVariant::DecimationInTime) {
      bit_reverter(input, output);
      core.template fft_kernel_dit<true>(output);
    } else {
      core.template fft_kernel_dif<true>(input, output);
      bit_reverter(output);
    }
  }

  /** Get frequency revolution of result of fft.
   * @tparam TF Data type of time step.
   * @param dt Time step.
   * @return Frequency resolution.
   */
  template <typename TF> TF df(const TF &dt) const {
    return TF{1} / (dt * static_cast<TF>(core.size));
  }

  /** Return frequency of an index in the output of the complex fft.
   * @tparam TF Data type of time step.
   * @param i Index in fft output array, for which the frequency is required.
   * @param dt Time step used in input for fft.
   * @return Frequency.
   */
  template <typename TF> TF freq(const std::size_t i, const TF &dt) const {
    assert(i < core.size);
    const auto _df = df(dt);
    if (i < core.size / 2) {
      return static_cast<TF>(i) * _df;
    } else {
      return -static_cast<TF>(core.size - i) * _df;
    }
  }

  /** Return frequencies for the output of the complex fft.
   * @tparam TF Type of time step and frequencies.
   * @param freqs Span where the frequencies will be stored. Size must be same
   * as given in constructor.
   * @param dt Time step used in input for fft.
   */
  template <typename TF> void freqs(std::span<TF> freqs, const TF &dt) const {
    assert(freqs.size() == core.size);
    const auto _df = df(dt);
    for (std::size_t i = 0; i < core.size / 2; ++i)
      freqs[i] = static_cast<TF>(i) * _df;

    for (std::size_t i = 0; i < core.size / 2; ++i)
      freqs[i + core.size / 2] = -static_cast<TF>(core.size / 2 - i) * _df;
  }

  /** Number of complex values treated. */
  const std::size_t size() const { return core.size; }

private:
  static T get_scaling_factor_fft(const std::size_t &size,
                                  const Invariant &invariant) {
    switch (invariant) {
    case Invariant::Amplitude:
      return T{1} / static_cast<T>(size);
    case Invariant::Energy:
      return T{1} / std::sqrt(static_cast<T>(size));
    case Invariant::Accumulate:
      return T{1};
    }
    assert(false);
    return 1;
  }

  static T get_scaling_factor_ifft(const std::size_t &size,
                                   const Invariant &invariant) {
    switch (invariant) {
    case Invariant::Amplitude:
      return T{1};
    case Invariant::Energy:
      return T{1} / std::sqrt(static_cast<T>(size));
    case Invariant::Accumulate:
      return T{1} / static_cast<T>(size);
    }
    assert(false);
    return 1;
  }

  FFTCore<T> core;
  BitReverter bit_reverter;
};

/** FFT for real numbers.
 * @tparam T Scale type.
 */
template <typename T> class RFFT {
public:
  /** Default constructor. */
  RFFT() {}

  /** Constructor.
   * @param size Number of real values to be processed.
   * @param invariant What to keep constant during the FFT. In the end this
   * defines the scaling of the input. Invariant::Amplitude means that you will
   * obtain the amplitude of the input signal. Invariant::Energy means that the
   * sum of squared values of input and output is the same (Parsevals theorem).
   */
  RFFT(const std::size_t &size, const Invariant &invariant)
      : core(size / 2, get_scaling_factor_fft(size, invariant),
             get_scaling_factor_ifft(size, invariant)),
        bit_reverter(size / 2), twiddle_r(size / 4) {

    const auto half_size = size / 2;
    const auto fac =
        static_cast<T>(-std::numbers::pi / static_cast<double>(half_size));

    for (std::size_t i = 0; i < twiddle_r.size(); ++i) {
      twiddle_r[i] = {-std::sin((i + 1) * fac), -std::cos((i + 1) * fac)};
    }
  }

  /** Perform fast Fourier transform.
   * @tparam Variant Underlying way to transform the data. Does not really
   * matter what you choose here. Performance seems similar. Result is the same.
   *  This is just there to test both variants.
   * @param input Input data to be transformed. Size must be as given in
   * constructor.
   * @param output Array where we will store the output. Size must size / 2
   *  or size / 2 + 1. If it is size / 2, the last frequency will be stored at
   *  output[0].imag(), if size is size / 2 + 1 the last entry will be stored at
   *  output[size / 2].real()
   *   The corresponding frequencies will be:
   *   0, 1/T, 2/T, ..., (size/2) / T
   * The scaling of the result depends on the Invariant used in the constructor.
   * If you use Invariant::Amplitude, the output will contain the amplitude of
   * the input, e.g. if you put in a sine with amplitude 4 at a given frequency,
   * the result will contain this half of this amplitude at the given frequency.
   * Note that it is only half, since the other half is contained in the
   * negative frequency (as the complex conjugate), but this is not returned.
   * Invariant::Energy will scale such that we fulfil Parsevals theorem, however
   * note that you have to account also for the negative frequencies here.
   * Meaning you have to double the contributions, but not for the first and for
   * the last frequency since these do not have contain negative parts.
   *   i.e. sum_i |input[i]|**2
   *      == |output[0]|**2 + |output.back()| **2
   *                + 2 * sum_i=1^size/2-2 |output[i]|**2
   *  Can point to same memory as input to do an inplace transform.
   */
  template <FFTCoreVariant Variant = FFTCoreVariant::DecimationInTime>
  void fft(std::span<const T> input, std::span<std::complex<T>> output) const {
    assert(input.size() == 2 * core.size);
    assert(output.size() == core.size + 1 || output.size() == core.size);
    auto input_c = span_cast<const std::complex<T>>(input);
    auto output_r = output.first(core.size);

    if constexpr (Variant == FFTCoreVariant::DecimationInTime) {
      bit_reverter(input_c, output_r);
      core.template fft_kernel_dit<false>(output_r);
    } else {
      core.template fft_kernel_dif<false>(input_c, output_r);
      bit_reverter(output_r);
    }

    combine_fft_result_for_real_fft(output);
  }

  /** Perform inverse fast Fourier transform where expected output are real
   * numbers.
   * From theoretical point of view, this means, that the value of negative
   * frequencies are the conjugate complex of the positive ones. So the negative
   * values are skipped and not even provided.
   * @tparam Variant Underlying way to transform the data. Does not really
   * matter what you choose here. Performance seems similar. Result is the same.
   *  This is just there to test both variants.
   * @param input Input data to be transformed. Size must be size / 2 or
   *  size /2 + 1) If size is size / 2, the last frequency is expected to be in
   *   input[0].imag() if size is size / 2 + 1, the last frequency is expected
   *   to be in input[size / 2].real(). See also description of fft().
   * @param output Array where we will store the output. Size must be the size
   *   given in the constructor. The scaling is such that when you do the
   *   irfft of an rfft, you will recover the original result. Can point to
   *   same memory as input to do inplace-transform.
   */
  template <FFTCoreVariant Variant = FFTCoreVariant::DecimationInTime>
  void ifft(std::span<const std::complex<T>> input, std::span<T> output) const {
    assert(input.size() == core.size + 1 || input.size() == core.size);
    assert(output.size() == 2 * core.size);

    auto output_c = span_cast<std::complex<T>>(output);
    prepare_data_for_inverse_real_fft(input, output_c);

    if constexpr (Variant == FFTCoreVariant::DecimationInTime) {
      bit_reverter(output_c);
      core.template fft_kernel_dit<true>(output_c);
    } else {
      core.template fft_kernel_dif<true>(output_c, output_c);
      bit_reverter(output_c);
    }
  }

  /** Get frequency revolution of result of rfft.
   * @param dt Time step.
   * @return Frequency resolution.
   */
  template <typename TF> TF df(const TF &dt) const {
    return TF{1} / (dt * static_cast<TF>(2 * core.size));
  }

  /** Return frequency of an index in the output of the real fft.
   * @tparam TF Type of time step.
   * @param i Index in fft output array, for which the frequency is required.
   * @param dt Time step used in input for fft.
   * @param Frequency.
   */
  template <typename TF> TF freq(const std::size_t i, const TF &dt) const {
    assert(i <= core.size);
    return static_cast<TF>(i) / (dt * static_cast<TF>(2 * core.size));
  }

  /** Return frequencies for the output of the real fft.
   * @tparam TF Type of time step and frequencies.
   * @param freqs Span where the frequencies will be stored. Size must be same
   * as output size of the rfft (i.e. size as given in constructor / 2 + 1).
   * @param dt Time step used in input for fft.
   */
  template <typename TF> void freqs(std::span<TF> freqs, const TF &dt) const {
    assert(freqs.size() == core.size + 1);
    const auto _df = df(dt);
    for (std::size_t i = 0; i < freqs.size(); ++i)
      freqs[i] = static_cast<TF>(i) * _df;
  }

  /** Number of real values treated. */
  const std::size_t size() const { return 2 * core.size; }

  /** This will combine a FFT result needed for real-numbered FFT.
   * @param v Result of complex fft, which got only real valued input.
   *   After the function call the output will contain the real-fft result.
   *   If the size is size/2, the last frequency is stored at v[0].imag(),
   *   If the size is size/2+1, the lats frequency is stored at
   *   v[size/2].real().
   */
  void combine_fft_result_for_real_fft(std::span<std::complex<T>> v) const {
    const auto half_size = core.size;
    assert(v.size() == half_size || v.size() == half_size + 1);
    const auto quarter_size = twiddle_r.size();
    for (std::size_t i = 0, k1 = 1, k2 = half_size - 1; i < quarter_size;
         i += 1, k1 += 1, k2 -= 1) {

      const auto t = twiddle_r[i];
      const auto fr = v[k1] + std::conj(v[k2]);
      const auto gr = v[k2] - std::conj(v[k1]);

      const auto p = t * gr;

      v[k1] = fr + std::conj(p);
      v[k2] = std::conj(fr) - p;
    }

    // store the last frequency at half_size if this index exists, else,
    // store it at v[0].imag()
    if (v.size() == half_size) {
      v[0] = {2 * (v[0].real() + v[0].imag()), 2 * (v[0].real() - v[0].imag())};
    } else if (v.size() == half_size + 1) {
      v[half_size] = {2 * (v[0].real() - v[0].imag()), 0};
      v[0] = {2 * (v[0].real() + v[0].imag()), 0};
    }
  }

  /** Prepare frequency domain data, which only contains the positive
   * frequencies to obtain a real ifft result.
   * @note iptr and optr are allowed to be the same variable.
   * @param input Frequency domain data as e.g. obtain by a real-fft. Size
   *   must either be size/2 if the last frequency is stored at iptr[0].imag(),
   * or size/2+1, if the last frequency is stored at iptr[size/2].real().
   * @param output Prepared data which can go into a inverse complex fft, and
   * such that one gets real-valued time domain data.
   */
  void
  prepare_data_for_inverse_real_fft(std::span<const std::complex<T>> iptr,
                                    std::span<std::complex<T>> optr) const {
    const auto half_size = core.size;
    const auto quarter_size = twiddle_r.size();
    assert(iptr.size() == half_size || iptr.size() == half_size + 1);

    for (std::size_t i = 0, k1 = 1, k2 = half_size - 1; i < quarter_size;
         i += 1, k1 += 1, k2 -= 1) {
      const auto t = twiddle_r[i];
      const auto fr = iptr[k1] + std::conj(iptr[k2]);
      const auto gr = iptr[k2] - std::conj(iptr[k1]);

      const auto p = std::conj(t) * gr;
      optr[k1] = fr + std::conj(p);
      optr[k2] = std::conj(fr) - p;
    }

    if (iptr.size() == half_size) {
      optr[0] = {iptr[0].real() + iptr[0].imag(),
                 iptr[0].real() - iptr[0].imag()};
    } else
      optr[0] = {iptr[0].real() + iptr[half_size].real(),
                 iptr[0].real() - iptr[half_size].real()};
  }

  template <typename TOut, typename TIn>
  static std::span<TOut> span_cast(std::span<TIn> c) {
    return std::span<TOut>(reinterpret_cast<TOut *>(c.data()),
                           reinterpret_cast<TOut *>(c.data() + c.size()));
  }

  static T get_scaling_factor_fft(const std::size_t &size,
                                  const Invariant &invariant) {
    switch (invariant) {
    case Invariant::Amplitude:
      return T{1} / static_cast<T>(2 * size);
    case Invariant::Energy:
      return T{1} / std::sqrt(static_cast<T>(4 * size));
    case Invariant::Accumulate:
      return T{1} / T{2};
    }
    assert(false);
    return 1;
  }

  static T get_scaling_factor_ifft(const std::size_t &size,
                                   const Invariant &invariant) {
    switch (invariant) {
    case Invariant::Amplitude:
      return T{1};
    case Invariant::Energy:
      return T{1} / std::sqrt(static_cast<T>(size));
    case Invariant::Accumulate:
      return T{1} / static_cast<T>(size);
    }
    assert(false);
    return 1;
  }
  FFTCore<T> core;
  BitReverter bit_reverter;
  std::vector<std::complex<T>> twiddle_r;
};

///** FFT for real numbers, not performing any bit reversing process.
// * This can make algorithms faster, when they do an fft, and afterwards and
// * ifft, like used for filtering or convolution. *
// * @tparam T Scale type.
// */
// template <typename T> class RFFTbrf {
// public:
//  /** Default constructor. */
//  RFFTbrf() {}
//
//  /** Constructor.
//   * @param size Number of real values to be processed.
//   * @param invariant What to keep constant during the FFT. In the end this
//   * defines the scaling of the input. Invariant::Amplitude means that you
//   will
//   * obtain the amplitude of the input signal. Invariant::Energy means that
//   the
//   * sum of squared values of input and output is the same (Parsevals
//   theorem).
//   */
//  RFFTbrf(const std::size_t &size, const Invariant &invariant)
//      : core(size / 2, get_scaling_factor_fft(size, invariant),
//             get_scaling_factor_ifft(size, invariant)),
//        bit_reverter(size / 2), twiddle_r_old(size / 4), twiddle_r(size / 4) {
//
//    const auto half_size = size / 2;
//    const auto fac =
//        static_cast<T>(-std::numbers::pi / static_cast<double>(half_size));
//
//    for (std::size_t i = 0; i < twiddle_r_old.size(); ++i) {
//      twiddle_r_old[i] = {-std::sin((i + 1) * fac), -std::cos((i + 1) * fac)};
//    }
//
//    twiddle_r[0] = {T{1}, T{0}};
//    std::size_t it = 1;
//    std::size_t chunk = 1;
//    std::size_t posi = 2;
//
//    for (std::size_t stage = 0; stage < core.nbits - 1; ++stage) {
//      auto posj = posi + 2 * chunk - 1;
//      for (std::size_t ic = 0; ic < chunk; ++ic, ++posi, --posj) {
//        const auto b1 = bit_reverter.bit_reverse_index(posi);
//        twiddle_r[it] = {-std::sin((b1)*fac), -std::cos((b1)*fac)};
//        ++it;
//      }
//      posi += chunk;
//      chunk <<= 1;
//    }
//  }
//
//  /** Perform fast Fourier transform.
//   * @param input Input data to be transformed. Size must be as given in
//   * constructor.
//   * @param output Array where we will store the output. Size must size / 2
//   + 1.
//   * The scaling of the result depends on the Invariant used in the
//   constructor.
//   * If you use Invariant::Amplitude, the output will contain the amplitude of
//   * the input, e.g. if you put in a sine with amplitude 4 at a given
//   frequency,
//   * the result will contain this half of this amplitude at the given
//   frequency.
//   * Note that it is only half, since the other half is contained in the
//   * negative frequency (as the complex conjugate), but this is not returned.
//   * Invariant::Energy will scale such that we fulfil Parsevals theorem,
//   however
//   * note that you have to account also for the negative frequencies here.
//   * Meaning you have to double the contributions, but not for the first and
//   for
//   * the last frequency since these do not have contain negative parts.
//   *   i.e. sum_i |input[i]|**2
//   *      == |output[0]|**2 + |output.back()| **2
//   *                + 2 * sum_i=1^size/2-2 |output[i]|**2
//   * Note: The imaginary parts of the first and the last numbers will always
//   * be zero (i.e. output.front().imag == 0, output.back().imag() == 0)
//   */
//  void fft(std::span<const T> input, std::span<std::complex<T>> output) const
//  {
//    assert(input.size() == 2 * core.size);
//    assert(output.size() == core.size + 1);
//
//    auto input_c = cast_scalar_to_complex(input);
//    core.template fft_kernel_dif<false>(input_c, output);
//    combine_fft_result_for_real_fft_bitreversed(output);
//  }
//
//  /** Perform inverse fast Fourier transform where expected output are real
//   * numbers.
//   * From theoretical point of view, this means, that the value of negative
//   * frequencies are the conjugate complex of the positive ones. So the
//   negative
//   * values are skipped and not even provided.
//   * @param input Input data to be transformed (size must be the size given in
//   * the constructor / 2).  The ordering of data must be the same as the
//   * result of the fft.
//   * @param output Array where we will store the output. Size must be the size
//   * given in the constructor. The scaling is such that when you do the
//   * irfft of an rfft, you will recover the original result.
//   */
//  template <FFTCoreVariant Variant = FFTCoreVariant::DecimationInTime>
//  void ifft(std::span<const std::complex<T>> input, std::span<T> output) const
//  {
//    assert(input.size() == core.size);
//    assert(output.size() == 2 * core.size);
//
//    auto output_c = cast_scalar_to_complex(output);
//    prepare_data_for_inverse_real_fft(input, output_c);
//    core.template fft_kernel_dit<true>(output_c);
//  }
//
//  /** Get frequency revolution of result of rfft.
//   * @param dt Time step.
//   * @return Frequency resolution.
//   */
//  template <typename TF> TF df(const TF &dt) const {
//    return TF{1} / (dt * static_cast<TF>(2 * core.size));
//  }
//
//  //  /** Return frequency of an index in the output of the real fft.
//  //   * @tparam TF Type of time step.
//  //   * @param i Index in fft output array, for which the frequency is
//  //   required.
//  //   * @param dt Time step used in input for fft.
//  //   * @param Frequency.
//  //   */
//  //  template <typename TF> TF freq(const std::size_t i, const TF &dt) const
//  {
//  //    assert(i <= core.size);
//  //    return static_cast<TF>(i) / (dt * static_cast<TF>(2 * core.size));
//  //  }
//  //
//  //  /** Return frequencies for the output of the real fft.
//  //   * @tparam TF Type of time step and frequencies.
//  //   * @param freqs Span where the frequencies will be stored. Size must be
//  //   same
//  //   * as output size of the rfft (i.e. size as given in constructor / 2 +
//  1).
//  //   * @param dt Time step used in input for fft.
//  //   */
//  //  template <typename TF> void freqs(std::span<TF> freqs, const TF &dt)
//  const
//  //  {
//  //    assert(freqs.size() == core.size + 1);
//  //    const auto _df = df(dt);
//  //    for (std::size_t i = 0; i < freqs.size(); ++i)
//  //      freqs[i] = static_cast<TF>(i) * _df;
//  //  }
//
//  /** Number of real values treated. */
//  const std::size_t size() const { return 2 * core.size; }
//
//  /** This will combine a FFT result needed for real-numbered FFT.
//   * @param v Result of complex fft, which got only real valued input.
//   *   After the function call the output will contain the real-fft result.
//   *   Size must be size/2+1.
//   */
//  void combine_fft_result_for_real_fft_bitreversed(
//      std::span<std::complex<T>> v) const {
//    //      std::span<std::complex<T>> v) const {
//    std::size_t chunk = 1;
//    std::size_t posi = 1;
//    const auto half_size = core.size;
//    // const auto quarter_size = twiddle_r.size();
//    // for (std::size_t i = 0, k1 = 1, k2 = half_size - 1; i < quarter_size;
//    //      i += 1, k1 += 1, k2 -= 1) {
//    //   std::cout << std::setw(3) << k1 << " | " << std::setw(3) << k2
//    //             << "  tw=" << twiddle_r_old[i] << std::endl;
//    // }
//    //
//    // std::cout << "----" << std::endl;
//    // for (std::size_t i = 0; i < half_size; ++i) {
//    //   auto j = bit_reverter.bit_reverse_index(i);
//    //   auto k = half_size - j;
//    //   std::cout << std::setw(3) << i << ": " << std::setw(3) << j << " | "
//    //             << std::setw(3) << k << " % " << std::setw(3)
//    //             << bit_reverter.bit_reverse_index(k) << std::setw(3)
//    //             << std::endl;
//    // }
//    //
//    // std::cout << "----" << std::endl;
//    std::size_t it = 0;
//    chunk = 1;
//    posi = 1;
//    // std::cout << std::setw(3) << posi << " | " << std::setw(3) << posi
//    //           << "  tw=" << twiddle_r[it] << std::endl;
//    combine_pair(twiddle_r[it], v[posi], v[posi]);
//    ++it;
//    ++posi;
//
//    for (std::size_t stage = 0; stage < core.nbits - 1; ++stage) {
//      auto posj = posi + 2 * chunk - 1;
//      for (std::size_t ic = 0; ic < chunk; ++ic, ++posi, --posj) {
//        // std::cout << std::setw(3) << posi << " | " << std::setw(3) << posj
//        //	  << "  tw=" << twiddle_r[it] << std::endl;
//        combine_pair(twiddle_r[it], v[posi], v[posj]);
//        ++it;
//      }
//      posi += chunk;
//      chunk <<= 1;
//    }
//
//    v[half_size] = {2 * (v[0].real() - v[0].imag()), 0};
//    v[0] = {2 * (v[0].real() + v[0].imag()), 0};
//
//    // for (std::size_t i = 0, k1 = 1, k2 = half_size - 1; i < quarter_size;
//    //      i += 1, k1 += 1, k2 -= 1) {
//    //
//    //   const auto t = twiddle_r[i];
//    //   const auto fr = v[k1] + std::conj(v[k2]);
//    //   const auto gr = v[k2] - std::conj(v[k1]);
//    //
//    //   const auto p = t * gr;
//    //
//    //   v[k1] = fr + std::conj(p);
//    //   v[k2] = std::conj(fr) - p;
//    // }
//    //
//    // v[half_size] = {2 * (v[0].real() - v[0].imag()), 0};
//    // v[0] = {2 * (v[0].real() + v[0].imag()), 0};
//  }
//
//  void combine_pair(const std::complex<T> &twiddle, std::complex<T> &a,
//                    std::complex<T> &b) const {
//    const auto fr = a + std::conj(b);
//    const auto gr = b - std::conj(a);
//    const auto p = twiddle * gr;
//    a = fr + std::conj(p);
//    b = std::conj(fr) - p;
//  }
//
//  ///** This will combine a FFT result needed for real-numbered FFT.
//  // * @param v Result of complex fft, which got only real valued input.
//  // *   After the function call the output will contain the real-fft result.
//  // *   Size must be size/2+1.
//  // */
//  // void combine_fft_result_for_real_fft(std::span<std::complex<T>> v) const
//  {
//  //  const auto half_size = core.size;
//  //  const auto quarter_size = twiddle_r.size();
//  //  for (std::size_t i = 0, k1 = 1, k2 = half_size - 1; i < quarter_size;
//  //       i += 1, k1 += 1, k2 -= 1) {
//  //
//  //    const auto t = twiddle_r[i];
//  //    const auto fr = v[k1] + std::conj(v[k2]);
//  //    const auto gr = v[k2] - std::conj(v[k1]);
//  //
//  //    const auto p = t * gr;
//  //
//  //    v[k1] = fr + std::conj(p);
//  //    v[k2] = std::conj(fr) - p;
//  //  }
//  //
//  //  v[half_size] = {2 * (v[0].real() - v[0].imag()), 0};
//  //  v[0] = {2 * (v[0].real() + v[0].imag()), 0};
//  //}
//
//  /** Prepare frequency domain data, which only contains the positive
//   * frequencies to obtain a real ifft result.
//   *  @note iptr and optr are allowed to be the same variable. However,
//   *  only the first size/2 values in optr will be filled.
//   *  @param input Frequency domain data as e.g. obtain by a real-fft. Size
//   * must be size / 2 + 1.
//   *  @param output Prepared data which can go into a inverse complex fft, and
//   * such that one gets real-valued time domain data. First `size/2` data
//   * points will be filled.
//   */
//  void
//  prepare_data_for_inverse_real_fft(std::span<const std::complex<T>> iptr,
//                                    std::span<std::complex<T>> optr) const {
//    const auto half_size = core.size;
//    const auto quarter_size = twiddle_r.size();
//
//    for (std::size_t i = 0, k1 = 1, k2 = half_size - 1; i < quarter_size;
//         i += 1, k1 += 1, k2 -= 1) {
//      const auto t = twiddle_r[i];
//      const auto fr = iptr[k1] + std::conj(iptr[k2]);
//      const auto gr = iptr[k2] - std::conj(iptr[k1]);
//
//      const auto p = std::conj(t) * gr;
//      optr[k1] = fr + std::conj(p);
//      optr[k2] = std::conj(fr) - p;
//    }
//
//    optr[0] = {iptr[0].real() + iptr[half_size].real(),
//               iptr[0].real() - iptr[half_size].real()};
//  }
//
//  static std::span<std::complex<T>> cast_scalar_to_complex(std::span<T> c) {
//    return std::span<std::complex<T>>(
//        reinterpret_cast<std::complex<T> *>(c.data()),
//        reinterpret_cast<std::complex<T> *>(c.data() + c.size()));
//  }
//
//  static std::span<const std::complex<T>>
//  cast_scalar_to_complex(std::span<const T> c) {
//    return std::span<const std::complex<T>>(
//        reinterpret_cast<const std::complex<T> *>(c.data()),
//        reinterpret_cast<const std::complex<T> *>(c.data() + c.size()));
//  }
//
//  static T get_scaling_factor_fft(const std::size_t &size,
//                                  const Invariant &invariant) {
//    switch (invariant) {
//    case Invariant::Amplitude:
//      return T{1} / static_cast<T>(2 * size);
//    case Invariant::Energy:
//      return T{1} / std::sqrt(static_cast<T>(4 * size));
//    }
//    assert(false);
//    return 1;
//  }
//
//  static T get_scaling_factor_ifft(const std::size_t &size,
//                                   const Invariant &invariant) {
//    switch (invariant) {
//    case Invariant::Amplitude:
//      return T{1};
//    case Invariant::Energy:
//      return T{1} / std::sqrt(static_cast<T>(size));
//    }
//    assert(false);
//    return 1;
//  }
//  FFTCore<T> core;
//  BitReverter bit_reverter;
//  std::vector<std::complex<T>> twiddle_r_old;
//  std::vector<std::complex<T>> twiddle_r;
//};

} // namespace r2fft
#endif
