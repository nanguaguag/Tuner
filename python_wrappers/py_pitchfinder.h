#ifndef PITCHFINDER_PY_PITCHFINDER_H
#define PITCHFINDER_PY_PITCHFINDER_H

#include "pitchfinder/harmonic_finder.h"
#include "py_array_helper.h"
#include "py_harmonic_finder_object.h"

#include "pitchfinder/pitch_finder.h"

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/complex.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/shared_ptr.h>

#include <complex>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <vector>

inline void py_pitchfinder(nanobind::module_ &m) {
  namespace nb = nanobind;
  using namespace nb::literals;

  nb::class_<pitchfinder::PitchFinder::Result>(m, "PitchFinderResult")
      .def_prop_ro(
          "frequency",
          [](const pitchfinder::PitchFinder::Result &r) {
            return r.frequency();
          },
          "Detected pitch frequency.")
      .def_prop_ro(
          "autocorrelation",
          [](const pitchfinder::PitchFinder::Result &r) {
            const auto ra = r.autocorrelation();
            std::vector<float> a(ra.begin(), ra.end());
            return move_vector_into_ndarray(a);
          },
          nb::rv_policy::copy, "Autocorrelation of signal.")
      .def_prop_ro(
          "spectrum",
          [](const pitchfinder::PitchFinder::Result &r) {
            const auto rs = r.spectrum();
            std::vector<std::complex<float>> s(rs.begin(), rs.end());
            return move_vector_into_ndarray(s);
          },
          nb::rv_policy::copy, "Signal spectrum..")
      .def_prop_ro(
          "dt", [](const pitchfinder::PitchFinder::Result &r) { return r.dt; },
          "Time step of sampes.")
      .def_prop_ro(
          "df", [](const pitchfinder::PitchFinder::Result &r) { return r.df; },
          "Frequency step in spectra.")
      .def_prop_ro(
          "harmonics_finding_frequency",
          [](const pitchfinder::PitchFinder::Result &r) {
            return r.harmonics_based_pitch.firstly_proposed_frequency;
          },
          "Starting frequency which was used for searching harmonics in "
          "spectra.")
      .def_prop_ro(
          "samples_start_index",
          [](const pitchfinder::PitchFinder::Result &r) {
            return r.samples_start_index;
          },
          "Start index of underlying samples.");

  nb::class_<pitchfinder::SequenceParas>(m, "SequenceParas")
      .def(nb::init<const float, const float, const std::size_t>(),
           "required_autocorrelation_similarity"_a = 0.5,
           "allowed_frequency_change"_a = 0.1, "lockin_length"_a = 2)
      .def_rw(
          "required_autocorrelation_similarity",
          &pitchfinder::SequenceParas::required_autocorrelation_similarity,
          "Required autocorrelation similarity to keep the sequency going.\n"
          "This uses cosine similarity as basis, which can get a value in the "
          "range -1 to 1.\n"
          "- A value of 1 means that the autocorrelation must be the same (or "
          "scaled) as the previous one to keep the sequency going.\n"
          "-  A value of 0 means, keep the sequence going even when there is "
          "no similarity.")
      .def_rw("allowed_frequency_change",
              &pitchfinder::SequenceParas::allowed_frequency_change,
              "Maximum allowed frequency change to keep the sequence going.\n"
              "This is relative to the base frequency. So the value should "
              "normally much less than 1 (value of one would allow any "
              "frequency from 0 to 2 times.")
      .def_rw(
          "lockin_length", &pitchfinder::SequenceParas::lockin_length,
          "Lock-in in at a frequency only if the sequency has the given size.");

  nb::class_<pitchfinder::PitchFinder>(m, "PitchFinder")
      .def(nb::init<const std::size_t, const int, const float, const float,
                    const float, const pitchfinder::SequenceParas &,
                    const pitchfinder::HarmonicFinder::Paras &>(),
           "chunk_size"_a, "sample_rate"_a, "frequency_min"_a = 20,
           "frequency_max"_a = 20000, "loss_compensation"_a = 0,
           "seq_paras"_a = pitchfinder::SequenceParas{},
           "harmonic_finder_paras"_a = pitchfinder::HarmonicFinder::Paras{},
           "Create pitch finder.\n"
           "Args:\n"
           "- chunk_size: Number of samples which will be put into the "
           "pitch-finding functions later-on\n"
           "- sample_rate: Sample rate in Hz of the samples which will be "
           "provided.\n"
           "- frequency_min: Minimum frequency in Hz, which is allowed to be "
           "detected.\n"
           "- frequency_max: Maximum frequency in Hz, which is allowed to be "
           "detected.\n"
           "loss_compensation: This allows to account (partially) for the loss "
           "in the autocorrelation due to zero-padding. 0 means no loss "
           "compensation, 1 means full loss compensation. Note that full loss "
           "compensation will most probably lead to unstable results, since we "
           "cannot clearly take shifts of multiple periods apart. So normally "
           "you would pass a value considerable smaller than 1.\n"
           "required_autocorrelation_similarity_local_peak: If autocorrelation "
           "of the previous result is similar enough, only search for a "
           "similar frequency based on a local maximum. -1 means, always "
           "search for local maximum, 1 disables search of a local maximum "
           "based on the previous result. Default: 0.5\n"
           "maximum_relative_frequency_change_local_peak: If looling for a "
           "similar frequencycompared to the previous result, only use the "
           "result, if the frequency does not change too much. 0 means the "
           "frequency must be exactly the same, 1 allows frequencies from 0 to "
           "twice the previous frequency. Default: 0.1\n"
           "- seq_paras: Parameters for enhancing detectoin based on detection "
           "history.\n"
           "- harmonic_finder_paras: Parameters for finding harmonic peaks in "
           "the frequency spectrum.")
      .def(
          "detect_autocorrelation_based",
          [](const pitchfinder::PitchFinder &p,
             const nb::ndarray<const float, nb::any_contig, nb::ndim<1>>
                 samples,
             const std::int64_t samples_start_index,
             std::shared_ptr<const pitchfinder::PitchFinder::Result>
                 result_previous) {
            auto r = std::make_shared<pitchfinder::PitchFinder::Result>();
            const auto n = samples.size();
            std::span<const float> s(samples.data(), n);
            std::optional<
                std::reference_wrapper<const pitchfinder::PitchFinder::Result>>
                r_prev;
            if (result_previous)
              r_prev = *result_previous;
            p.detect_autocorrelation_based(s, samples_start_index, *r, r_prev);
            return r;
          },
          "samples"_a, "samples_start_index"_a = 0,
          "previous_result"_a = std::nullopt)
      .def(
          "detect_autocorrelation_and_spectrum_based",
          [](const pitchfinder::PitchFinder &p,
             const nb::ndarray<const float, nb::any_contig, nb::ndim<1>>
                 samples,
             const std::int64_t samples_start_index,
             std::shared_ptr<const pitchfinder::PitchFinder::Result>
                 result_previous) {
            auto r = std::make_shared<pitchfinder::PitchFinder::Result>();
            const auto n = samples.size();
            std::span<const float> s(samples.data(), n);
            std::optional<
                std::reference_wrapper<const pitchfinder::PitchFinder::Result>>
                r_prev;
            if (result_previous)
              r_prev = *result_previous;
            p.detect_autocorrelation_and_spectrum_based(s, samples_start_index,
                                                        *r, r_prev);
            return r;
          },
          "samples"_a, "samples_start_index"_a = 0,
          "previous_result"_a = std::nullopt)
      .def(
          "create_harmonic_finder",
          [](const pitchfinder::PitchFinder &p,
             std::shared_ptr<const pitchfinder::PitchFinder::Result> result,
             std::shared_ptr<const pitchfinder::PitchFinder::Result>
                 result_previous) {
            std::optional<
                std::reference_wrapper<const pitchfinder::PitchFinder::Result>>
                r_prev;
            if (result_previous)
              r_prev = *result_previous;
            PyHarmonicFinder h;
            h.finder = p.create_harmonic_finder(*result, r_prev);
            // store results in object to keep memory alive!
            h.result = result;
            h.result_prev = result_previous;
            return h;
          },
          "result"_a, "previous_result"_a = std::nullopt,
          "Create dedicated harmonic finder based on pitch detection results.\n"
          "Args:\n"
          "- result: Pitch detection result.\n"
          "- previous_result: Pitch detection result, obtained before result. "
          "Can be None if not available.\n"
          "Return: HarmonicFinder.");
}

#endif
