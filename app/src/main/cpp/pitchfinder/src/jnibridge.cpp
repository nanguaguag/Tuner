#include <jni.h>

#include "pitchfinder/harmonic_finder.h"
#include "pitchfinder/jnihelper.h"
#include "pitchfinder/oboe_source.h"
#include "pitchfinder/pitch_finder.h"
#include "pitchfinder/windowing.h"

#include <algorithm>
#include <optional>

extern "C" JNIEXPORT jlong JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_initJNI(JNIEnv *env,
                                                      jobject thiz) {
  auto *ptr = new pitchfinder::OboeSource();
  return reinterpret_cast<jlong>(ptr);
}
extern "C" JNIEXPORT void JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_cleanupJNI(JNIEnv *env,
                                                         jobject thiz,
                                                         jlong cpp_object) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);
  delete ptr;
}

extern "C" JNIEXPORT void JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_updateParameters(
    JNIEnv *env, jobject thiz, jlong cpp_object, jint chunk_size,
    jfloat overlap, jfloat frequency_min, jfloat frequency_max,
    jfloat seq_required_autocorrelation_similarity,
    jfloat seq_allowed_frequency_change, jint seq_lock_in_length,
    jfloat harmonic_allowed_tolerance, jfloat harmonic_mean_radius_limit,
    jint harmonic_max_gap, jfloat harmonic_required_peak_to_noise_ratio,
    jfloat harmonic_required_relative_threshold, jint harmonic_check_range_min,
    jint harmonic_check_range_max) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);
  const float loss_compensation = 0;
  const auto window_type = pitchfinder::Window::Rectangular;

  ptr->update_parameters(
      static_cast<std::size_t>(chunk_size), static_cast<float>(overlap),
      static_cast<float>(frequency_min), static_cast<float>(frequency_max),
      loss_compensation,
      pitchfinder::SequenceParas{
          static_cast<float>(seq_required_autocorrelation_similarity),
          static_cast<float>(seq_allowed_frequency_change),
          static_cast<std::size_t>(seq_lock_in_length)},
      pitchfinder::HarmonicFinder::Paras{
          static_cast<float>(harmonic_allowed_tolerance),
          static_cast<float>(harmonic_mean_radius_limit),
          static_cast<std::size_t>(harmonic_max_gap),
          static_cast<float>(harmonic_required_peak_to_noise_ratio),
          static_cast<float>(harmonic_required_relative_threshold),
          {static_cast<int>(harmonic_check_range_min),
           static_cast<int>(harmonic_check_range_max)},
          window_type});
}

extern "C" JNIEXPORT jboolean JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_start(JNIEnv *env, jobject thiz,
                                                    jlong cpp_object) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);
  return static_cast<jboolean>(ptr->start());
}

extern "C" JNIEXPORT void JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_stop(JNIEnv *env, jobject thiz,
                                                   jlong cpp_object) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);
  ptr->stop();
}

extern "C" JNIEXPORT jboolean JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_obtainResult(
    JNIEnv *env, jobject thiz, jlong cpp_object, jfloatArray spectrum_squared,
    jfloatArray autocorrelation, jfloatArray harmonics,
    jfloatArray results_floating_point, jlongArray results_integer) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);

  auto pitch_results_ptr = ptr->obtain_result_blocking();

  if (!pitch_results_ptr) {
    return static_cast<jboolean>(false);
  }

  bool fail = false;

  /*----------------------------------------------------------------------------
   * handle spectrum
   *--------------------------------------------------------------------------*/
  {
    JNIArray<jfloat, jfloatArray> jni_array(env, spectrum_squared);
    const auto cpp_array = pitch_results_ptr->spectrum_squared();
    if (cpp_array.size() == jni_array.size() && jni_array) {
      std::ranges::transform(cpp_array, jni_array.data(),
                             [](auto x) { return static_cast<jfloat>(x); });
    } else {
      fail = true;
    }
  }

  /*----------------------------------------------------------------------------
   * handle autocorrelation
   *--------------------------------------------------------------------------*/
  {
    JNIArray<jfloat, jfloatArray> jni_array(env, autocorrelation);
    const auto cpp_array = pitch_results_ptr->autocorrelation();
    if (cpp_array.size() == jni_array.size() && jni_array) {
      std::ranges::transform(cpp_array, jni_array.data(),
                             [](auto x) { return static_cast<jfloat>(x); });
    } else {
      fail = true;
    }
  }

  /*----------------------------------------------------------------------------
   * handle harmonics
   *--------------------------------------------------------------------------*/
  {
    JNIArray<jfloat, jfloatArray> jni_array(env, harmonics);
    if (jni_array) {
      std::ranges::fill(jni_array, 0);
      for (auto &h : pitch_results_ptr->harmonics_based_pitch.harmonics) {
        if (h.harmonic_number < jni_array.size())
          jni_array[h.harmonic_number] = h.frequency;
      }
    } else {
      fail = true;
    }
  }

  /*----------------------------------------------------------------------------
   * handle floating point scalars
   *--------------------------------------------------------------------------*/
  {
    JNIArray<jfloat, jfloatArray> jni_array(env, results_floating_point);
    if (jni_array.size() >= 10 && jni_array) {
      jni_array[0] = static_cast<jfloat>(pitch_results_ptr->frequency());
      jni_array[1] = static_cast<jfloat>(pitch_results_ptr->dt);
      jni_array[2] = static_cast<jfloat>(pitch_results_ptr->df);
      jni_array[3] = static_cast<jfloat>(pitch_results_ptr->root_mean_square);
      jni_array[4] = static_cast<jfloat>(
          pitch_results_ptr->harmonics_based_pitch.energy.absolute);
      jni_array[5] = static_cast<jfloat>(
          pitch_results_ptr->harmonics_based_pitch.energy.relative);
      jni_array[6] =
          static_cast<jfloat>(pitch_results_ptr->spectrum_squared_range[0]);
      jni_array[7] =
          static_cast<jfloat>(pitch_results_ptr->spectrum_squared_range[1]);
      jni_array[8] =
          static_cast<jfloat>(pitch_results_ptr->autocorrelation_range[0]);
      jni_array[9] =
          static_cast<jfloat>(pitch_results_ptr->autocorrelation_range[1]);
    }
  }

  /*----------------------------------------------------------------------------
   * handle integer scalars
   *--------------------------------------------------------------------------*/
  {
    JNIArray<jlong, jlongArray> jni_array(env, results_integer);
    if (jni_array.size() >= 1 && jni_array) {
      jni_array[0] = static_cast<jlong>(pitch_results_ptr->samples_start_index);
    }
  }

  return true;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_obtainResultSimple(
    JNIEnv *env, jobject thiz, jlong cpp_object,
    jfloatArray results_floating_point, jlongArray results_integer) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);

  auto pitch_results_ptr = ptr->obtain_result_blocking();

  if (!pitch_results_ptr) {
    return static_cast<jboolean>(false);
  }

  bool fail = false;

  /*----------------------------------------------------------------------------
   * handle floating point scalars
   *--------------------------------------------------------------------------*/
  {
    JNIArray<jfloat, jfloatArray> jni_array(env, results_floating_point);
    if (jni_array.size() >= 10 && jni_array) {
      jni_array[0] = static_cast<jfloat>(pitch_results_ptr->frequency());
      jni_array[1] = static_cast<jfloat>(pitch_results_ptr->dt);
      jni_array[2] = static_cast<jfloat>(pitch_results_ptr->df);
      jni_array[3] = static_cast<jfloat>(pitch_results_ptr->root_mean_square);
      jni_array[4] = static_cast<jfloat>(
          pitch_results_ptr->harmonics_based_pitch.energy.absolute);
      jni_array[5] = static_cast<jfloat>(
          pitch_results_ptr->harmonics_based_pitch.energy.relative);
      jni_array[6] =
          static_cast<jfloat>(pitch_results_ptr->spectrum_squared_range[0]);
      jni_array[7] =
          static_cast<jfloat>(pitch_results_ptr->spectrum_squared_range[1]);
      jni_array[8] =
          static_cast<jfloat>(pitch_results_ptr->autocorrelation_range[0]);
      jni_array[9] =
          static_cast<jfloat>(pitch_results_ptr->autocorrelation_range[1]);
    }
  }

  /*----------------------------------------------------------------------------
   * handle integer scalars
   *--------------------------------------------------------------------------*/
  {
    JNIArray<jlong, jlongArray> jni_array(env, results_integer);
    if (jni_array.size() >= 1 && jni_array) {
      jni_array[0] = static_cast<jlong>(pitch_results_ptr->samples_start_index);
    }
  }

  return true;
}

extern "C" JNIEXPORT jint JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_getSampleRate(JNIEnv *env,
                                                            jobject thiz,
                                                            jlong cpp_object) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);
  return static_cast<jint>(ptr->sample_rate());
}

extern "C" JNIEXPORT jint JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_getSamples(JNIEnv *env,
                                                         jobject thiz,
                                                         jlong cpp_object,
                                                         jfloatArray samples) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);
  JNIArray<jfloat, jfloatArray> jni_array(env, samples);
  auto s = jni_array.as_span();
  auto r = ptr->get_latest_samples(s);
  std::ranges::fill(s.subspan(r.num_samples), float{2e6});
  return r.sample_rate;
}

extern "C" JNIEXPORT void JNICALL
Java_de_moekadu_tuner_pitchfinder_PitchFinder_setExtraSamplesBufferDuration(
    JNIEnv *env, jobject thiz, jlong cpp_object, jfloat duration_in_seconds) {
  auto ptr = reinterpret_cast<pitchfinder::OboeSource *>(cpp_object);
  ptr->set_samples_buffer_duration(static_cast<float>(duration_in_seconds));
}
