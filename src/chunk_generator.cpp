#include "pitchfinder/chunk_generator.h"

#include <cassert>
#include <cstdint>
#include <limits>
#include <mutex>

namespace pitchfinder {

ChunkGenerator::ChunkGenerator(const std::size_t capacity)
    : buffer(capacity), push_buffer(capacity) {}

ChunkGenerator::ChunkGenerator(std::span<const float> data,
                               const std::int32_t sample_rate)
    : buffer(data.size()), push_buffer(data.size()) {
  push(data, sample_rate);
}

ChunkGenerator::~ChunkGenerator() { abort_blocking_obtain(); }

void ChunkGenerator::resize(const std::size_t capacity) {
  std::lock_guard lk2(push_mutex);
  if (push_buffer.capacity() == capacity)
    return;

  std::lock_guard lk(buffer_mutex);
  const auto index_end =
      push_buffer.empty() ? buffer.index_end() : push_buffer.index_end();
  buffer.resize(capacity);
  if (!push_buffer.empty()) {
    if (sample_rate_push != _sample_rate ||
        push_buffer.index_begin() != buffer.index_end()) {
      buffer.reset(push_buffer.index_begin());
    }
    buffer.push(push_buffer);
    push_buffer.reset();
  }
  push_buffer.resize(capacity);
}

void ChunkGenerator::push(std::span<const float> data,
                          const std::int32_t sample_rate) {
  std::lock_guard lock2(push_mutex);
  std::unique_lock lock{buffer_mutex, std::try_to_lock};

  if (lock.owns_lock()) {
    if (sample_rate != this->_sample_rate) {
      // clears and advances the index correctly
      buffer.drop(std::numeric_limits<std::size_t>::max(),
                  /*clear_soft_deleted_values=*/true);
      this->_sample_rate = sample_rate;
    }

    if (!push_buffer.empty()) {
      if (sample_rate == sample_rate_push) {
        if (push_buffer.index_begin() != buffer.index_end())
          buffer.reset(push_buffer.index_begin());
        buffer.push(push_buffer);
      } else {
        buffer.reset(push_buffer.index_end());
      }
      push_buffer.reset();
    }

    buffer.push(data);

    lock.unlock();
    cv.notify_all();
  } else {
    if (push_buffer.empty() || sample_rate_push != sample_rate)
      push_buffer.reset(count);
    push_buffer.push(data);
    sample_rate_push = sample_rate;
  }

  count += data.size();
}

ChunkGenerator::ChunkDetails
ChunkGenerator::obtain_blocking(std::span<float> data, const std::size_t drop) {
  if (data.size() > buffer.capacity()) {
    throw std::runtime_error("ChunkGenerator: Data to be obtained must not be "
                             "larger than the buffer capacity.");
  }
  std::unique_lock lock(buffer_mutex);
  cv.wait(lock, [this, data] {
    return buffer.size() >= data.size() || _abort_obtain;
  });

  const auto index_begin = buffer.index_begin();
  std::size_t num_data{0};
  if (!_abort_obtain) {
    num_data = buffer.obtain_first(data);
    buffer.drop(drop);
  }
  _abort_obtain = false;
  return ChunkDetails{index_begin, num_data, _sample_rate};
}

ChunkGenerator::ChunkDetails
ChunkGenerator::obtain_available(std::span<float> data,
                                 const std::size_t drop) {
  std::unique_lock lock(buffer_mutex);

  const auto index_begin = buffer.index_begin();
  const auto num_data = buffer.obtain_first(data);
  buffer.drop(drop);
  return {index_begin, num_data, _sample_rate};
}

ChunkGenerator::ChunkDetails
ChunkGenerator::obtain_last(std::span<float> data,
                            const bool include_soft_deleted) {
  // when input memory is zero, just return sample rate and end index
  if (data.empty()) {
    std::unique_lock lock2(push_mutex);
    if (push_buffer.size() > 0)
      return {push_buffer.index_end(), 0, sample_rate_push};
    lock2.unlock();
    std::lock_guard lock(buffer_mutex);
    return {buffer.index_end(), 0, _sample_rate};
  }

  std::unique_lock lock2(push_mutex);
  const auto num_push = push_buffer.size();

  if (num_push >= data.size()) {
    const auto s = push_buffer.obtain_last(data);
    return {push_buffer.index_end() - s, s, sample_rate_push};
  }

  if (num_push == 0)
    lock2.unlock();

  std::lock_guard lock(buffer_mutex);

  // push buffer is incompatible to buffer -> don't return data from buffer.
  // warning: num_push > 0 must come first, since otherwise we are not allowed
  //   to access the push-buffer related data anymore, since we unlocked before.
  if (num_push > 0 && (sample_rate_push != _sample_rate ||
                       push_buffer.index_begin() != buffer.index_end())) {
    const auto s = push_buffer.obtain_last(data);
    return {push_buffer.index_end() - s, s, sample_rate_push};
  }

  // find how many values we have to copy from the normal buffer
  const auto num_buffer_to_copy =
      std::min(buffer.size(include_soft_deleted), data.size() - num_push);

  std::size_t index_end = 0;
  std::size_t num_return = 0;

  // in case we have values in push buffer, copy them first and free the lock
  if (num_push > 0) {
    // we leave num_buffer_to_copy untouched, since there the buffer data will
    // go later on
    const auto s = push_buffer.obtain_last(data.subspan(num_buffer_to_copy));
    num_return += s;
    index_end = push_buffer.index_end();
    lock2.unlock();
  }

  // copy data from buffer
  if (num_buffer_to_copy > 0) {
    const auto s = buffer.obtain_last(data.first(num_buffer_to_copy),
                                      include_soft_deleted);
    assert(s == num_buffer_to_copy);
    num_return += s;
  }

  if (num_push == 0)
    index_end = buffer.index_end();

  return {index_end - num_return, num_return, _sample_rate};
}

void ChunkGenerator::abort_blocking_obtain() {
  std::unique_lock lock(buffer_mutex);
  _abort_obtain = true;
  lock.unlock();
  cv.notify_all();
}

std::size_t ChunkGenerator::next_absolute_obtain_index() const {
  std::lock_guard lock(buffer_mutex);
  return buffer.index_begin();
}

std::size_t ChunkGenerator::capacity() const {
  std::lock_guard lock(buffer_mutex);
  return buffer.capacity();
}

void ChunkGenerator::clear() {
  std::lock_guard lock2(push_mutex);
  std::lock_guard lock(buffer_mutex);
  buffer.reset();
  push_buffer.reset();
  _sample_rate = -1;
  sample_rate_push = -1;
  count = 0;
}

std::int32_t ChunkGenerator::sample_rate() const {
  {
    std::lock_guard lock2(push_mutex);
    if (!push_buffer.empty())
      return sample_rate_push;
  }
  std::lock_guard lock(buffer_mutex);
  return _sample_rate;
}

} // namespace pitchfinder
