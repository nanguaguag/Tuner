#ifndef PITCHFINDER_PY_HARMONIC_FINDER_H
#define PITCHFINDER_PY_HARMONIC_FINDER_H

#include "pitchfinder/windowing.h"
#include "py_array_helper.h"
#include "py_harmonic_finder_object.h"

#include "pitchfinder/harmonic.h"
#include "pitchfinder/harmonic_finder.h"

#include <complex>
#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/array.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

#include <format>
#include <optional>
#include <stdexcept>
#include <vector>

inline void py_harmonic_finder(nanobind::module_ &m) {
  namespace nb = nanobind;
  using namespace nb::literals;

  nb::class_<pitchfinder::HarmonicFinder::DetailedHarmonic>(m, "Harmonic")
      .def(
          "__init__",
          [](pitchfinder::HarmonicFinder::DetailedHarmonic *h,
             int harmonic_number, float frequency, std::size_t spectrum_index) {
            new (h) pitchfinder::HarmonicFinder::DetailedHarmonic{
                harmonic_number,
                frequency,
                spectrum_index,
                frequency,
                frequency,
                frequency,
                float{0},
                float{0},
                pitchfinder::HarmonicFinder::FailedReason::Success};
          },
          "harmonic_number"_a, "frequency"_a, "spectrum_index"_a,
          "Create harmonic.\n"
          "Args:\n"
          "- harmonic_number: Harmonic number.\n"
          "- frequency: Frequency of harmonic, This is not necessarily the "
          "spectrum_index * df, since it can be a more accurate "
          "representation.\n"
          "- spectrum_index: Index in spectrum, where this harmonic belongs "
          "to.")
      .def_rw("harmonic_number",
              &pitchfinder::HarmonicFinder::DetailedHarmonic::harmonic_number,
              "Harmonic number")
      .def_rw("frequency",
              &pitchfinder::HarmonicFinder::DetailedHarmonic::frequency,
              "Frequency")
      .def_rw(
          "predicted_frequency",
          &pitchfinder::HarmonicFinder::DetailedHarmonic::predicted_frequency,
          "Predicted frequency before finding it.")
      .def_rw("minimum_allowed_frequency",
              &pitchfinder::HarmonicFinder::DetailedHarmonic::
                  minimum_allowed_frequency,
              "Minimum frequency within a frequency can be assigned to the "
              "harmonic.")
      .def_rw("maximum_allowed_frequency",
              &pitchfinder::HarmonicFinder::DetailedHarmonic::
                  maximum_allowed_frequency,
              "Maximum frequency within a frequency can be assigned to the "
              "harmonic.")
      .def_rw("spectrum_index",
              &pitchfinder::HarmonicFinder::DetailedHarmonic::spectrum_index,
              "Spectrum index")
      .def_rw("mean_radius",
              &pitchfinder::HarmonicFinder::DetailedHarmonic::mean_radius,
              "Mean radius")
      .def_rw(
          "peak_to_noise_ratio",
          &pitchfinder::HarmonicFinder::DetailedHarmonic::peak_to_noise_ratio,
          "Peak to noise ratio of peak.")
      .def_prop_ro(
          "state",
          [](const pitchfinder::HarmonicFinder::DetailedHarmonic &h)
              -> std::string {
            switch (h.failed_reason) {
            case pitchfinder::HarmonicFinder::FailedReason::
                OutsideFrequencyRange:
              return "outside frequency range";
            case pitchfinder::HarmonicFinder::FailedReason::
                TooCloseToNeighboringHarmonic:
              return "too close to neighboring harmonic";
            case pitchfinder::HarmonicFinder::FailedReason::NoLocalMaximum:
              return "no local maximum";
            case pitchfinder::HarmonicFinder::FailedReason::BelowThreshold:
              return "below threshold";
            case pitchfinder::HarmonicFinder::FailedReason::
                PeakToNoiseRatioTooLow:
              return "peak to noise ratio too low";
            case pitchfinder::HarmonicFinder::FailedReason::Success:
              return "success";
            }
            throw std::runtime_error("harmonic state is unhandled");
          },
          "Harmonic state.")
      .def_prop_ro(
          "base_frequency",
          [](const pitchfinder::HarmonicFinder::DetailedHarmonic &h) {
            return h.base_frequency();
          },
          "Base frequency of harmonic (i.e. frequency / harmonic_number).")
      .def("__repr__",
           [](const pitchfinder::HarmonicFinder::DetailedHarmonic &h) {
             return std::format("Harmonic(h={}, f={}Hz)", h.harmonic_number,
                                h.frequency);
           });

  nb::class_<pitchfinder::HarmonicFinder::Paras>(m, "HarmonicFinderParas")
      .def(
          "__init__",
          [](pitchfinder::HarmonicFinder::Paras *paras,
             const float allowed_tolerance, const float mean_radius_limit,
             const std::size_t max_gap,
             const float required_peak_to_noise_ratio,
             const float required_relative_threshold,
             const std::array<int, 2> harmonic_check_range,
             const std::string &window_type) {
            auto window = pitchfinder::Window::Rectangular;
            if (window_type == "welch") {
              window = pitchfinder::Window::Welch;
            } else if (window_type == "blackman") {
              window = pitchfinder::Window::Blackman;
            } else if (window_type == "hann") {
              window = pitchfinder::Window::Hann;
            } else if (window_type == "rectangular") {
              window = pitchfinder::Window::Rectangular;
            } else {
              throw std::runtime_error(
                  std::format("Invalid window type: \"{}\", available types "
                              "are \"welch\", \"blackman\", \"hann\".",
                              window_type));
            }

            new (paras) pitchfinder::HarmonicFinder::Paras(
                allowed_tolerance, mean_radius_limit, max_gap,
                required_peak_to_noise_ratio, required_relative_threshold,
                harmonic_check_range, window);
          },
          "allowed_tolerance"_a = 0.12, "mean_radius_limit"_a = 5.7,
          "max_gap"_a = 3, "required_peak_to_noise_ratio"_a = 3,
          "required_relative_threshold"_a = 0.0001,
          "harmonic_check_range"_a = std::array{-4, 4},
          "window_type"_a = "welch", "Create parameters for harmonic finder.")
      .def_rw("allowed_tolerance",
              &pitchfinder::HarmonicFinder::Paras::allowed_tolerance,
              "Tolerance which defines when a frequency is still considered a "
              "harmonic.\n This is a dimensionless value relative to the base "
              "frequency.")
      .def_rw("mean_radius_limit",
              &pitchfinder::HarmonicFinder::Paras::mean_radius_limit,
              "Limit for computing mean over indices.\n"
              "This is used to avoid excessive large kernels for computing the "
              "mean at a single index, which can make computations very "
              "expensive. This is in indices, but a can use a float value.")
      .def_rw("max_gap", &pitchfinder::HarmonicFinder::Paras::max_gap,
              "Maximum gap between two harmonics.\n"
              " E.g. if we search harmonics and start at harmonic 3, then we "
              "might fail to find  harmonic 4 and 5, but then again find 6. So "
              "the gap is 2 (harmonic 4 and 5 are missing). If max_gap would "
              "be 2, it would be fine to go on with 6, if max gap would be 0 "
              "or 1, we would stop the searching at harmonic 3.")
      .def_rw("required_peak_to_noise_ratio",
              &pitchfinder::HarmonicFinder::Paras::required_peak_to_noise_ratio,
              "Minimum required peak-to-noise ratio for a peak to be a "
              "harmonic.Maximum gap between two harmonics.")
      .def_rw("required_relative_threshold",
              &pitchfinder::HarmonicFinder::Paras::required_relative_threshold,
              "Threshold that a local maximum is used as such.\n"
              "If a spectrum value of a harmonic is below the harmonic where "
              "the search was started, it will not treated as a valid "
              "harmonic. The parameter defines the ratio. So e.g. 0.1 means "
              "the spectrum value harmonic must not be smaller than 0.1 times "
              "the spectrum value of the  initial harmonic.")
      .def_rw("harmonic_check_range",
              &pitchfinder::HarmonicFinder::Paras::harmonic_check_range,
              "Factor to check for a base frequency.\n"
              " Given an initial frequency f_i, we check for variants of this "
              "range (end included), with the following formula:\n"
              "  if harmonic_check < 0:\n"
              "     f_base = f_i / (1 - harmonic_check)\n"
              "  else:\n"
              "     f_base = f_i * (harmonic_check + 1)\n"
              "  Meaning e.g. (where hc means harmonic_check)\n"
              "     ...\n"
              "     hc = -2 -> f_i / 3\n"
              "     hc = -1 -> f_i / 2\n"
              "     hc =  0 -> f_i\n"
              "     hc =  1 -> f_i * 2\n"
              "     hc =  2 -> f_i * 3\n"
              "     ...")
      .def_prop_rw(
          "window_type",
          [](const pitchfinder::HarmonicFinder::Paras &paras) {
            switch (paras.window_type) {
            case pitchfinder::Window::Rectangular:
              return "rectangular";
            case pitchfinder::Window::Hann:
              return "hann";
            case pitchfinder::Window::Welch:
              return "welch";
            case pitchfinder::Window::Blackman:
              return "blackman";
            }
            throw std::runtime_error("Undefined name for window type.");
          },
          [](pitchfinder::HarmonicFinder::Paras &paras,
             const std::string &window_type) {
            if (window_type == "welch") {
              paras.window_type = pitchfinder::Window::Welch;
            } else if (window_type == "blackman") {
              paras.window_type = pitchfinder::Window::Blackman;
            } else if (window_type == "hann") {
              paras.window_type = pitchfinder::Window::Hann;
            } else if (window_type == "rectangular") {
              paras.window_type = pitchfinder::Window::Rectangular;
            } else {
              throw std::runtime_error(
                  std::format("Invalid window type: \"{}\", available types "
                              "are \"welch\", \"blackman\", \"hann\".",
                              window_type));
            }
          },
          "window_type"_a,
          "Window type for computing spectrum. Options are \"rectangular\", "
          "\"hann\", \"blackman\", \"welch\".");

  nb::class_<PyHarmonicFinder>(m, "HarmonicFinder")
      .def(
          "__init__",
          [](PyHarmonicFinder *h,
             const nb::ndarray<const std::complex<float>, nb::ndim<1>> spectrum,
             const float df,
             std::optional<nb::ndarray<const std::complex<float>, nb::ndim<1>>>
                 spectrum_previous,
             const float spectrum_time_shift, const float frequency_min,
             const float frequency_max,
             const pitchfinder::HarmonicFinder::Paras &paras) {
            new (h) PyHarmonicFinder();

            // copy spectrum to owned memory
            const auto v = spectrum.view();
            h->spectrum.resize(v.shape(0));
            h->spectrum_squared.resize(v.shape(0));
            for (std::size_t i = 0; i < v.shape(0); ++i) {
              h->spectrum[i] = v(i);
              h->spectrum_squared[i] = std::norm(v(i));
            }

            // copy previous spectrum to owned memory
            if (spectrum_previous.has_value()) {
              const auto w = spectrum_previous->view();
              h->spectrum_previous.resize(w.shape(0));
              for (std::size_t i = 0; i < w.shape(0); ++i) {
                h->spectrum_previous[i] = w(i);
              }
            }

            h->finder.reset(h->spectrum, h->spectrum_squared,
                            h->spectrum_previous, spectrum_time_shift, df,
                            frequency_min, frequency_max, paras);
          },
          "spectrum"_a, "df"_a, "spectrum_previous"_a = std::nullopt,
          "spectrum_time_shift"_a = 0, "frequency_min"_a = 20,
          "frequency_max"_a = 20000,
          "paras"_a = pitchfinder::HarmonicFinder::Paras{},
          "Create harmonic finder\n"
          "Args:\n"
          "- spectrum: Spectrum of samples (complex).\n"
          "- df: Frequency difference between two neighboring values in the "
          "spectrum\n"
          "- spectrum_previous: Spectrum of at earlier time. This should "
          "either be the spectrum based on samples directly before spectrum, "
          "or with some overlap. Can be empty if not available.\n"
          "- spectrum_time_shift: Time shift between spectrum and "
          "spectrum_previous. This should be a positive number (how many "
          "seconds spectrum comes after spectrum_previous).\n"
          "- frequency_min: Frequencies smaller than this value are not "
          "considered as valid base frequency.\n"
          "- frequency_max: Frequencies larger than this value are not "
          "considered as valid base frequency.\n"
          "- paras: Parameters for adjusting the finding method.")
      .def(
          "find_initial_harmonic",
          [](const PyHarmonicFinder &h, float frequency)
              -> std::optional<pitchfinder::HarmonicFinder::DetailedHarmonic> {
            const auto harmonic =
                h.finder.find_initial_harmonic_detailed(frequency);
            return harmonic;
            // if (!harmonic.has_value())
            //   return std::nullopt;
            // return pitchfinder::HarmonicFinder::DetailedHarmonic{
            //     harmonic->harmonic_number,
            //     harmonic->frequency,
            //     harmonic->spectrum_index,
            //     harmonic->frequency,
            //     harmonic->frequency,
            //     harmonic->frequency,
            //	0,
            //     pitchfinder::HarmonicFinder::FailedReason::Success};
          },
          "frequency"_a,
          "Find a suitable harmonic for given base frequency.\n"
          "Args:\n"
          "- frequency: Base frequency.\n"
          "Return: Harmonic or None.")
      .def(
          "complete_harmonics",
          [](const PyHarmonicFinder &h,
             const pitchfinder::HarmonicFinder::DetailedHarmonic
                 &initial_harmonic) {
            std::vector<pitchfinder::HarmonicFinder::DetailedHarmonic> r;
            h.finder.complete_harmonics(initial_harmonic, r);
            return r;
          },
          "initial_harmonic"_a,
          "Find all harmonics, starting from an initial harmonic.\n"
          "Args:\n"
          "- initial_harmonic: Staring point for finding more harmonics\n"
          "Return: List with all harmonics found, sorted according to harmonic "
          "number.")
      .def(
          "rating",
          [](const PyHarmonicFinder &h,
             const std::vector<pitchfinder::HarmonicFinder::DetailedHarmonic>
                 &harmonics) { return h.finder.compute_rating(harmonics); },
          "harmonics"_a,
          "Compute a rating value for a set of harmonics.\n"
          "More is better.\n"
          "Args:\n"
          "- harmonics: Harmonics to rate."
          "Return: Rating value\n");
#if 0
      .def(
          "find_best_matching_harmonics",
          [](const PyHarmonicFinder &h, float frequency, int lowest_subharmonic,
             int highest_higher_harmonic) {
            std::vector<pitchfinder::HarmonicFinder::DetailedHarmonic> r;
            h.finder.find_best_matching_harmonics(
                frequency, r, lowest_subharmonic, highest_higher_harmonic);
            return r;
          },
          "frequency"_a = 0, "lowest_subharmonic"_a = 6,
          "highest_higher_harmonic"_a = 2,
          "Find best matching harmonics\n"
          "- frequency: Frequency, for which to find harmonics, where the "
          "frequency itself is not necessarily the base frequency, but the one "
          "of one harmonic, or subharmonic. If this is 0, we will use the "
          "global maximum of the spectrum as a starting point.\n"
          "- param lowest_subharmonic: This means that the lowest base "
          "frequency we test is the frequency given above, divided by this "
          "value.\n"
          "- highest_higher_harmonic: This means, that the highest base "
          "frequency which we test, is the frequency given above multiplied by "
          "this value. This would render the frequency above to be a "
          "subharmonic.\n"
          "Return: List with all harmonics found, sorted according to harmonic "
          "number.");
#endif
}

#endif
