#include "pitchfinder/oboe_source.h"
#include "pitchfinder/logging.h"
#include "pitchfinder/pitch_finder.h"
#include "pitchfinder/result_queue.h"

#include <cstdint>
#include <limits>
#include <mutex>
#include <oboe/AudioStreamBuilder.h>
#include <oboe/Definitions.h>

#include <stop_token>
#include <thread>

namespace pitchfinder {

bool OboeSource::start() {
  // must be called before lock since it has its own lock
  stop();

  //  LOGV("Starting oboe source");
  std::lock_guard lk(config_mutex);

  stream = create_stream();
  if (!stream) {
    return false;
  }

  // clean up previous data, this is not needed for the pitch finding itself,
  // but we do it to keep consistency.
  chunk_generator.clear();
  const auto chunk_generator_size =
      std::max(4 * pitch_finder_paras.chunk_size, std::size_t{8192});
  chunk_driven_buffer_size.store(chunk_generator_size);
  // it is possible, that the class should be able to return a certain
  // number of samples, in this case we have might have to make the buffer
  // bigger. The corresponding values are set by
  // `set_samples_buffer_duration(...)` and `onAudioReady(...)`.
  chunk_generator.resize(
      std::max(chunk_generator_size, samples_driven_buffer_size.load()));

  result_queue.clear();

  const auto result = stream->requestStart();

  if (result != oboe::Result::OK) {
    return false;
  }

  // LOGV("Starting oboe source: creating thread");
  pitch_finder_thread = std::jthread([this](std::stop_token stoken) {
    PitchFinder pitch_finder;
    PitchFinderParas pitch_finder_paras_local;

    int sample_rate = 0;
    std::vector<float> samples;
    std::size_t drop;

    ResultQueue::ResultPtr pitch = result_queue.create();
    ResultQueue::ResultPtr pitch_previous;

    while (!stoken.stop_requested()) {
      bool recreate_pitch_finder = false;
      {
        std::lock_guard lk(config_mutex);
        if (pitch_finder_paras_local.change_id !=
            pitch_finder_paras.change_id) {
          pitch_finder_paras_local = pitch_finder_paras;
          drop = std::max(
              std::size_t{1},
              static_cast<std::size_t>(std::round(
                  (1 - pitch_finder_paras_local.overlap) *
                  static_cast<float>(pitch_finder_paras_local.chunk_size))));
          // LOGV("Chunk size=%d, drop=%d, overlap=%f",
          //      pitch_finder_paras_local.chunk_size, drop,
          //      pitch_finder_paras_local.overlap);
          recreate_pitch_finder = true;
        }
      }

      if (samples.size() != pitch_finder_paras_local.chunk_size) {
        samples.resize(pitch_finder_paras_local.chunk_size);
      }

      const auto details =
          chunk_generator.obtain_blocking(samples, drop, stoken);

      if (details.chunk_size > 0) {
        recreate_pitch_finder =
            recreate_pitch_finder || sample_rate != details.sample_rate;
        sample_rate = details.sample_rate;
      } else {
        // chunk size is only 0 if the stop token fired
        break;
      }

      if (recreate_pitch_finder) {
        pitch_finder =
            PitchFinder(samples.size(), static_cast<int>(sample_rate),
                        pitch_finder_paras_local.frequency_min,
                        pitch_finder_paras_local.frequency_max,
                        pitch_finder_paras_local.loss_compensation,
                        pitch_finder_paras_local.seq_paras,
                        pitch_finder_paras_local.harmonic_finder_paras);
        // LOGV("Chunk size=%d, drop=%d", samples.size(), drop);
        const auto chunk_generator_size = std::max(
            4 * pitch_finder_paras_local.chunk_size, std::size_t{8192});
        chunk_driven_buffer_size.store(chunk_generator_size);
        // it is possible, that the class should be able to return a certain
        // number of samples, in this case we have might have to make the buffer
        // bigger. The corresponding values are set by
        // `set_samples_buffer_duration(...)` and `onAudioReady(...)`.
        chunk_generator.resize(
            std::max(chunk_generator_size, samples_driven_buffer_size.load()));
      }

      pitch_previous = pitch;
      pitch = result_queue.create();

      // find pitch
      pitch_finder.detect_autocorrelation_and_spectrum_based(
          samples, details.index_begin, *pitch, *pitch_previous);

      if (pitch->frequency() > 0) {
        result_queue.push(pitch);
      }
    }
  });
  pitch_finder_thread_stop_token = pitch_finder_thread.get_stop_token();

  return true;
}

void OboeSource::stop() {
  std::unique_lock lk(config_mutex);
  // LOGV("Stopping oboe source");
  if (stream) {
    stream->close();
    stream.reset();
  }
  pitch_finder_thread.request_stop();

  // the following calls are thread safe, so we can release the lock already
  lk.unlock();
  result_queue.abort_pop();
  result_queue.clear();
}

void OboeSource::update_parameters(
    std::optional<std::size_t> chunk_size, std::optional<float> overlap,
    std::optional<float> frequency_min, std::optional<float> frequency_max,
    std::optional<float> loss_compensation,
    std::optional<SequenceParas> seq_paras,
    std::optional<HarmonicFinder::Paras> harmonic_finder_paras) {
  std::lock_guard lk(config_mutex);
  bool changed = false;

  if (chunk_size.has_value() &&
      chunk_size.value() != pitch_finder_paras.chunk_size) {
    changed = true;
    pitch_finder_paras.chunk_size = chunk_size.value();
  }

  if (overlap.has_value() && overlap.value() != pitch_finder_paras.overlap) {
    changed = true;
    pitch_finder_paras.overlap = overlap.value();
  }

  if (frequency_min.has_value() &&
      frequency_min.value() != pitch_finder_paras.frequency_min) {
    changed = true;
    pitch_finder_paras.frequency_min = frequency_min.value();
  }

  if (frequency_max.has_value() &&
      frequency_max.value() != pitch_finder_paras.frequency_max) {
    changed = true;
    pitch_finder_paras.frequency_max = frequency_max.value();
  }

  if (loss_compensation.has_value() &&
      loss_compensation.value() != pitch_finder_paras.loss_compensation) {
    changed = true;
    pitch_finder_paras.loss_compensation = loss_compensation.value();
  }

  if (seq_paras.has_value() &&
      seq_paras.value() != pitch_finder_paras.seq_paras) {
    changed = true;
    pitch_finder_paras.seq_paras = seq_paras.value();
  }

  if (harmonic_finder_paras.has_value() &&
      harmonic_finder_paras.value() !=
          pitch_finder_paras.harmonic_finder_paras) {
    changed = true;
    pitch_finder_paras.harmonic_finder_paras = harmonic_finder_paras.value();
  }

  if (changed)
    ++pitch_finder_paras.change_id;
}

std::int32_t OboeSource::sample_rate() const {
  return chunk_generator.sample_rate();
}

ResultQueue::ResultPtr OboeSource::obtain_result_blocking() {
  bool is_running;
  {
    std::lock_guard lk(config_mutex);
    const auto stopped = !pitch_finder_thread_stop_token.stop_possible() ||
                         pitch_finder_thread_stop_token.stop_requested();
    is_running = !stopped;
  }

  return is_running ? result_queue.pop() : ResultQueue::ResultPtr();
}

void OboeSource::set_samples_buffer_duration(const float duration_in_seconds) {
  samples_buffer_duration.store(duration_in_seconds);
}

OboeSource::SamplesMetaData
OboeSource::get_latest_samples(std::span<float> samples) {
  const auto details =
      chunk_generator.obtain_last(samples, /* include_soft_deleted= */ true);
  return {details.chunk_size, details.sample_rate};
}

oboe::DataCallbackResult
OboeSource::onAudioReady(oboe::AudioStream *audio_stream, void *audio_data,
                         int32_t num_frames) {
  const auto required_buffer_duration = samples_buffer_duration.load();

  std::span<float> data(reinterpret_cast<float *>(audio_data),
                        static_cast<std::size_t>(num_frames));

  const auto sample_rate = audio_stream->getSampleRate();

  // check if we must change the chunk generator size
  // unfortunately this needs access to some atomic variables, and in worst
  // cast involves memory frees and allocs. But the latter should happen very
  // rarely, so that it can be tolerated.
  const auto required_buffer_size = static_cast<std::size_t>(
      std::round(static_cast<float>(std::max(std::int32_t{0}, sample_rate)) *
                 required_buffer_duration));
  samples_driven_buffer_size.store(required_buffer_size);
  const auto chunk_generator_capacity =
      std::max(required_buffer_size, chunk_driven_buffer_size.load());
  // this will only do anything if the size changes
  chunk_generator.resize(chunk_generator_capacity);

  chunk_generator.push(data, sample_rate);

  return oboe::DataCallbackResult::Continue;
}

void OboeSource::onErrorAfterClose(oboe::AudioStream *audio_audio,
                                   oboe::Result result) {
  bool is_running;
  std::unique_lock lk(config_mutex);
  stream.reset();
  is_running = _is_started;
  lk.unlock();

  // this has it's own lock, so call this after unlocking!
  if (is_running)
    start();
}

std::shared_ptr<oboe::AudioStream> OboeSource::create_stream() {
  oboe::AudioStreamBuilder builder;
  std::shared_ptr<oboe::AudioStream> s;
  auto result = builder.setSharingMode(oboe::SharingMode::Shared)
                    ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
                    ->setChannelCount(1)
                    ->setFormat(oboe::AudioFormat::Float)
                    ->setDirection(oboe::Direction::Input)
                    ->setFormatConversionAllowed(true)
                    ->setPackageName(package_name)
                    ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
                    ->setDataCallback(this)
                    ->setErrorCallback(this)
                    ->openStream(s);
  return s;
}

} // namespace pitchfinder
