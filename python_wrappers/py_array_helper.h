#ifndef PITCHFINDER_PY_ARRAY_HELPER_H
#define PITCHFINDER_PY_ARRAY_HELPER_H

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>

#include <vector>

template <typename T>
nanobind::ndarray<nanobind::numpy, T>
move_vector_into_ndarray(std::vector<T> &v) {
  struct Tmp {
    std::vector<T> v;
  };
  auto *tmp = new Tmp;
  tmp->v = std::move(v);
  nanobind::capsule deleter(tmp, [](void *p) noexcept { delete (Tmp *)p; });
  return nanobind::ndarray<nanobind::numpy, T>(tmp->v.data(), {tmp->v.size()},
                                               deleter);
}

#endif
