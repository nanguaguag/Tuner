#ifndef PITCHFINDER_CHUNK_GENERATOR_H
#define PITCHFINDER_CHUNK_GENERATOR_H

#include "pitchfinder/circular_buffer.h"

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <span>

namespace pitchfinder {

/** Chunk generator class.
 * This will return previously added data in chunks, where overlap between chunk
 * is possible by telling how many data points to drop while obtaining a new
 * chunk.
 */
class ChunkGenerator {
public:
  struct ChunkDetails {
    std::size_t index_begin;
    std::size_t chunk_size;
    std::int32_t sample_rate;
  };
  /** Default constructor. */
  ChunkGenerator() = default;

  /** Constructor.
   * @param capacity Maximum amount data, which can be stored.
   */
  explicit ChunkGenerator(std::size_t capacity);

  /** Constructor.
   * This creates a chunk generator around a given data array. The capacity will
   * be equal to the input data. Still you can push more data into the buffer
   * later on.
   * @param data Initial data, which will be stored in the chunk generator. The
   *   capacity will match the amount of data.
   * @param sample_rate Sample rate of data. Basically this is returned again in
   *   the `obtain...`-methods.
   */
  explicit ChunkGenerator(std::span<const float> data,
                          std::int32_t sample_rate);

  /** Destructor. */
  ~ChunkGenerator();

  /** Change capacity.
   * @note This will invalidate existing data!
   */
  void resize(std::size_t capacity);

  /** Push new data into the chunk generator.
   * @param data Data which should be pushed here.
   * @param sample_rate Sample rate of data. This info will be returned later on
   *   in the obtain-methods. If the sample rate changes, old data will be
   *   deleted.
   */
  void push(std::span<const float> data, std::int32_t sample_rate);

  /** Obtain data, while waiting for data if not enough is available..
   * This obtains data from the buffer. If not enough data is available, this it
   * blocks the thread and waits until enough data is available. In order to
   * stop waiting `abort_blocking_obtain()`, can be called (from another
   * thread).
   * @param data Array, which will be filled with the first available buffer
   * data. This array will either be completely filled or not at all when
   * `abort_blocking_obtain()` has been called.
   * @param drop After copying values to the data, the given number of data
   * points will be dropped from the chunk generator, such that in the next call
   * of `obtain_...(...)`, the first sample will be `num_drop` behind the first
   * returned sample during this call. Note that if `abort_obtain(...)` is
   * called, no data will be dropped.
   * @return Chunk details. Number of samples will always be data.size(), with
   *   the exception, that `abort_obtain(...)` was called while waiting for
   *   data.
   */
  ChunkDetails obtain_blocking(std::span<float> data, std::size_t drop);

  /** Obtain data, but don't block.
   * @param data Array where the data will be stored. This will either be filled
   * completely, or, if not enough data is available, with all data which
   * currently available.
   * @param drop After copying the values, the given number of values will
   * be dropped from the chunk generator, such that in the next call of of
   * `obtain...(...)`, the first sample will be `num_drop` behind the first
   * returned sample during this call (or number of available data points, if
   * less data points are available).
   * @return Chunk details.
   */
  ChunkDetails obtain_available(std::span<float> data, std::size_t drop);

  /** Obtain newest data.
   * @param data Here we store the data.
   * @param include_soft_deleted Allows to cpy also values to data, which have
   *   been dropped before, but still are available in the internal buffers.
   * @return Chunk details.
   */
  ChunkDetails obtain_last(std::span<float> data, bool include_soft_deleted);

  /** Abort waiting for data from obtain.
   * Obviously, this must be called from another thread than obtain.
   * Note that if no blocking obtain is pending, the next blocking obtain will
   * be aborted directly. This is needed, since otherwise we can unfortunate
   * race conditions when `obtain_blocking(...)` and
   * `abort_blocking_obtain(...)` are called at the same time. */
  void abort_blocking_obtain();

  /** Absolute index of next obtain chunk.
   * This is the absolute index of the first sample which will be stored in the
   * next chunk by `obtain_blocking(...)` or `obtain_available(...)`.
   * @return Next absolute index.
   */
  std::size_t next_absolute_obtain_index() const;

  /** Capacity of underlying storage. */
  std::size_t capacity() const;

  /** Delete underlying data. */
  void clear();

  /** Currently set sample rate.
   * This will return the sample rate provided to the last push call.
   */
  std::int32_t sample_rate() const;

private:
  /** Mutex which protects the `buffer`. */
  mutable std::mutex buffer_mutex;

  /** Condition variable which notifies `obtain_blocking(...)`.
   * This notifies obtain_blocking(), when new data has been pushed into the
   * chunk generator.
   */
  std::condition_variable cv;

  /** Message variable, telling to abort a blocking obtain.
   * Access only when owning the `buffer_mutex`.
   */
  bool _abort_obtain{false};

  /** Buffer where the data is stored.
   * Access only when owning the `buffer_mutex`.
   */
  CircularBuffer<float> buffer;

  /** Sample rate of data stored in buffer.
   * Access only when owning the `buffer_mutex`.
   */
  std::int32_t _sample_rate{-1};

  /** Mutex, which is only used during push. */
  mutable std::mutex push_mutex;

  /** Only allowed to be accessed inside `push(...)`.
   * Access only when owning the `push_mutex`.
   */
  CircularBuffer<float> push_buffer;

  /** Sample rate of data stored in push buffer.
   * Access only when owning the `push_mutex`.
   */
  std::int32_t sample_rate_push{-1};

  /** Total count of data pushed.
   * Only allowed to be modified within `push(...)` and `clear(...)`.
   * Access only when owning the `push_mutex`.
   */
  std::size_t count{0};
};

} // namespace pitchfinder

#endif
