#ifndef PITCHFINDER_JNI_HELPER_HPP
#define PITCHFINDER_JNI_HELPER_HPP

#include <jni.h>

#include <cstddef>
#include <span>

template <typename T, typename A> class JNIArray {
public:
  JNIArray(JNIEnv *env, A array)
      : env(env), array(array), _size(env->GetArrayLength(array)),
        ptr(reinterpret_cast<T *>(
            env->GetPrimitiveArrayCritical(array, nullptr))) {}
  ~JNIArray() {
    if (ptr != nullptr)
      env->ReleasePrimitiveArrayCritical(array, ptr, JNI_ABORT);
  }
  [[nodiscard]] std::size_t size() const { return _size; }

  T &operator[](const std::size_t i) { return ptr[i]; }
  const T &operator[](const std::size_t i) const { return ptr[i]; }
  T *data() { return ptr; }
  const T *data() const { return ptr; }
  T *begin() { return ptr; }
  T *end() { return ptr + static_cast<std::ptrdiff_t>(_size); }
  const T *begin() const { return ptr; }
  const T *end() const { return ptr + static_cast<std::ptrdiff_t>(_size); }
  std::span<T> as_span() { return std::span<T>(ptr, _size); }
  std::span<const T> as_span() const { return std::span<const T>(ptr, _size); }
  operator bool() { return ptr != nullptr; }

private:
  JNIEnv *env;
  A array;
  std::size_t _size;
  T *ptr;
};

#endif
