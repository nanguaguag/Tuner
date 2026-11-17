#ifndef PITCHFINDER_PY_CHUNK_GENERATOR_H
#define PITCHFINDER_PY_CHUNK_GENERATOR_H

#include "py_array_helper.h"

#include "pitchfinder/chunk_generator.h"

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/pair.h>

#include <span>
#include <utility>
#include <vector>

inline void py_chunk_generator(nanobind::module_ &m) {
  namespace nb = nanobind;
  using namespace nb::literals;

  nb::class_<pitchfinder::ChunkGenerator>(m, "ChunkGenerator")
      .def(
          "__init__",
          [](pitchfinder::ChunkGenerator *c,
             const nb::ndarray<const float, nb::any_contig, nb::ndim<1>>
                 input) {
            const auto n = input.size();
            std::span<const float> s(input.data(), n);
            new (c) pitchfinder::ChunkGenerator(s, 1);
          },
          "input"_a,
          "Create chunk generator.\n"
          "Args:\n"
          "- input: Input array (one column), which should be split into "
          "chunks.")
      .def(
          "obtain",
          [](pitchfinder::ChunkGenerator &c, const std::size_t chunk_size,
             const std::size_t num_drop) {
            std::vector<float> result(chunk_size);
            const auto details = c.obtain_available(result, num_drop);
            result.resize(details.chunk_size);
            return std::make_pair(details.index_begin,
                                  move_vector_into_ndarray(result));
          },
          "chunk_size"_a, "drop"_a = 0,
          "Obtain chunk.\n"
          "Args:\n"
          "- chunk_size: Chunk size to return. Note that the returned chunk "
          "can be smaller, in case that there is not enough data left.\n"
          "- num_drop: How much data to drop from the chunk generator after "
          "copying data to the chunk, which is returned.\n"
          "Return: (absolute index of first value in returned chunk, "
          "numpy.array with next chunk.");
}

#endif
