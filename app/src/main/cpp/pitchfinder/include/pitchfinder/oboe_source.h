#ifndef PITCHFINDER_OBOE_SOURCE_H
#define PITCHFINDER_OBOE_SOURCE_H

#include "pitchfinder/chunk_generator.h"
#include "pitchfinder/harmonic_finder.h"
#include "pitchfinder/pitch_finder.h"
#include "pitchfinder/result_queue.h"
#include <cstdint>
#include <oboe/AudioStreamCallback.h>
#include <oboe/Oboe.h>

#include <memory>
#include <mutex>
#include <thread>

namespace pitchfinder {

class OboeSource : public oboe::AudioStreamDataCallback,
                   public oboe::AudioStreamErrorCallback {
private:
  struct PitchFinderParas {
    std::size_t change_id{0};
    std::size_t chunk_size{8192};
    float overlap{0.8};
    float frequency_min{20};
    float frequency_max{20000};
    float loss_compensation{0};
    SequenceParas seq_paras;
    HarmonicFinder::Paras harmonic_finder_paras;
  };

public:
  /** Meta data when getting samples. */
  struct SamplesMetaData {
    std::size_t num_samples;
    std::int32_t sample_rate;
  };

  /** Start pitch detection.
   * @return true on success, false if failed.
   */
  bool start();

  /** Stop pitch detection. */
  void stop();

  /** Update parameters.
   * @note This can be called on the fly, so you can change parameters while the
   * pitch detection is running. However, there will be memory (de)allocations),
   * resulting in dropping frames or short delays.
   * @param chunk_size Chunk size for evaluating frequencies.
   * @param overlap Overlap between two succeeding evaluation chunks. Must be in
   * range 0 <= overlap < 1.
   * @param frequency_min Minimum allowed frequency to be detected.
   * @param frequency_max Maximum allowed frequency to be detected.
   * @param loss_compensation Loss compensation when evaluation autocorrelation.
   * @param seq_paras Parameters for treating sequences of similar frequency.
   * @param harmonic_finder_paras Parameters for finding harmonics in spectrum.
   */
  void update_parameters(
      std::optional<std::size_t> chunk_size, std::optional<float> overlap,
      std::optional<float> frequency_min, std::optional<float> frequency_max,
      std::optional<float> loss_compensation,
      std::optional<SequenceParas> seq_paras,
      std::optional<HarmonicFinder::Paras> harmonic_finder_paras);

  /** Sample rate, which was used during the last onAudioReady-call.
   * Mostly you don't need this, since `obtain_result_blocking()` as well as
   * `get_latest_samples()` always return the corresponding sample rate.
   */
  std::int32_t sample_rate() const;

  /** Get new result and remove it from the internal queue.
   * If currently no result is available, this will block until one becomes
   * available. However, only, if pitch detection is currently running. If no
   * pitch detection is running, this will immediately return with and empty
   * ptr. When `stop_pitch_detection()` is called, this will also return with
   * and empty ptr.
   */
  ResultQueue::ResultPtr obtain_result_blocking();

  /** Size of samples buffer, which can obtained via get_latest_samples().
   * This is not needed for the pitch detection, but just allow to obtain
   * samples explicitly when ever needed.
   * @param duration_in_seconds Duration for samples to be stored. Number of
   *   samples is then
   *   `number_of_samples = duration_in_seconds * sample_rate.
   */
  void set_samples_buffer_duration(float duration_in_seconds);

  /** Obtain latest samples.
   * Obtain latest samples. If a specific number of samples is required, call
   * `set_samples_buffer_duration(...)`.
   * @param samples Memory where to copy the samples.
   * @return Meta data with number of samples, which we were able to copy into
   * `samples` as well as with sample rate.
   */
  SamplesMetaData get_latest_samples(std::span<float> samples);

  oboe::DataCallbackResult onAudioReady(oboe::AudioStream *audio_stream,
                                        void *audio_data,
                                        int32_t num_frames) override;

  void onErrorAfterClose(oboe::AudioStream *audio_audio,
                         oboe::Result result) override;

private:
  /** Create new stream. */
  std::shared_ptr<oboe::AudioStream> create_stream();

  /** Name of package.
   * Seems to be important to set this to the context.getPackageName() as
   * otherwise it could be that we fail to get recording permissions.
   */
  std::string package_name;

  /** This mutex protects basically all class members. */
  std::mutex config_mutex;

  /** Message flag which signals to stop the pitch_finder_thread.
   * Access must be protected under config_mutex.
   */
  bool stop_thread_flag{false};

  /** Flag which tells if the pitchfinder was started.
   * Access must be protected under config_mutex.
   */
  bool _is_started{false};

  std::jthread pitch_finder_thread;
  /** Pitch finder parameters.
   * Access must be protected under config_mutex.
   */
  PitchFinderParas pitch_finder_paras;

  std::shared_ptr<oboe::AudioStream> stream;

  /** Buffer which stores samples and returns chunks for the pitch detection. */
  ChunkGenerator chunk_generator;
  /** Here we store the pitch finder results. */
  ResultQueue result_queue{4};

  // /** Currently used sample rate.
  //  * This is the value we obtained during the last onAudioReady-call.
  //  * This is protected by the `extra_samples_buffer_mutex`.
  //  */
  // std::int32_t _sample_rate{0};

  /** Duration which defines how many samples should be at least stored.
   * This defines how many samples one can obtain.
   */
  std::atomic<float> samples_buffer_duration{0};

  std::atomic<std::size_t> samples_driven_buffer_size{0};
  std::atomic<std::size_t> chunk_driven_buffer_size{0};
};

} // namespace pitchfinder

#endif
