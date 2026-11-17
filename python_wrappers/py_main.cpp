#include "py_autocorrelation.h"
#include "py_chunk_generator.h"
#include "py_harmonic_finder.h"
#include "py_pitchfinder.h"
#include "py_spectrum.h"
#include "py_wave_reader.h"

#include "nanobind/nanobind.h"

NB_MODULE(pitchfinder, m) {
  py_wave_reader(m);
  py_autocorrelation(m);
  py_chunk_generator(m);
  py_harmonic_finder(m);
  py_pitchfinder(m);
  py_spectrum(m);
}
