#ifndef PITCHFINDER_CIRCULAR_BUFFER_H
#define PITCHFINDER_CIRCULAR_BUFFER_H

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <span>
#include <vector>

namespace pitchfinder {

/** Simple circular buffer class. */
template <typename T> class CircularBuffer {
private:
  struct ChunkIndices {
    std::size_t c1_begin;
    std::size_t c1_end;
    std::size_t c2_begin;
    std::size_t c2_end;
    std::size_t num_chunk1() const { return c1_end - c1_begin; }
    std::size_t num_chunk2() const { return c2_end - c2_begin; }
    std::span<const T> chunk1(std::span<const T> b) const {
      return b.subspan(c1_begin, num_chunk1());
    }
    std::span<const T> chunk2(std::span<const T> b) const {
      return b.subspan(c2_begin, num_chunk2());
    }
  };

public:
  /** Default constructor. */
  CircularBuffer() = default;
  /** Constructor.
   * @param capacity Number of values, the buffer can store.
   * @param index_begin Absolute begin index of first data point which will be
   * added.
   */
  explicit CircularBuffer(const std::size_t capacity,
                          const std::size_t index_begin = 0)
      : buffer(capacity), _index_begin(index_begin), _index_end(index_begin) {}

  /** Empty the buffer.
   * @param index_begin Absolute begin index of next data point which will be
   * pushed.
   */
  void reset(const std::size_t index_begin = 0) {
    _index_begin = index_begin;
    _index_end = index_begin;
    buffer_index_end = 0;
    num_values_including_soft_deleted = 0;
  }

  /** Resize buffer to new capacity.
   * This keeps as much data as possible. If the size shrinks, the latest data
   * is kept.
   * @param capacity New capacity.
   */
  void resize(const std::size_t capacity) {
    const auto iprev = compute_chunk_indices(/*include_soft_deleted=*/true);

    if (capacity > buffer.size()) { // growing size
      buffer.resize(capacity);

      // shift chunk 1 to end of new extended buffer
      if (iprev.num_chunk1() > 0) {
        const auto c1 = iprev.chunk1(buffer);
        std::ranges::copy_backward(iprev.chunk1(buffer), buffer.end());
      }
    } else if (capacity < buffer.size()) { // smaller size
      const auto size_old = size();
      // three possibilities:
      // 1. chunk 2 still fits and chunk 1 empty: leave as it is
      // 2. chunk 2 still fits and chunk 1 is not empty: move last part of chunk
      //      1 forward
      // 3. chunk 2 fits exactly the capacity and chunk 1 is not empty:
      //     leave as it is, but correct index_begin
      // 4. chunk 2 does not fit: move last part of chunk 2 to beginning of
      //     buffer no need to care about chunk 1 for the two following reasons:
      //    - if chunk 2 starts at 0 -> it will fill the whole buffer, so
      //         no space for chunk 1 left.
      //    - if chunk 2 starts behind 0 -> implies that chunk 1 is empty.
      if (iprev.c2_end < capacity && iprev.num_chunk1() > 0) { // 2.
        const auto num_chunk1_new =
            std::min(iprev.num_chunk1(), capacity - iprev.c2_end);
        const auto it_chunk1_new =
            std::ranges::next(buffer.begin(), capacity - num_chunk1_new);
        std::ranges::copy(iprev.chunk1(buffer).last(num_chunk1_new),
                          it_chunk1_new);
        // the first argument also holds soft-deleted values, so ensure that we
        // don't grow in size compared to the old size.
        const auto size_new =
            std::min(num_chunk1_new + iprev.num_chunk2(), size_old);
        _index_begin = _index_end - size_new;
      } else if (iprev.c2_end == capacity && iprev.num_chunk1() > 0) { // 3.
        // the first argument also holds soft-deleted values, so ensure that we
        // don't grow in size compared to the old size.
        const auto size_new = std::min(iprev.num_chunk2(), size_old);
        _index_begin = _index_end - size_new;
      } else if (iprev.c2_end > capacity) { // 4.
        const auto num_chunk2_new = std::min(iprev.num_chunk2(), capacity);
        std::ranges::copy(iprev.chunk2(buffer).last(num_chunk2_new),
                          buffer.begin());
        buffer_index_end = num_chunk2_new;
        // the first argument also holds soft-deleted values, so ensure that we
        // don't grow in size compared to the old size.
        const auto size_new = std::min(num_chunk2_new, size_old);
        _index_begin = _index_end - size_new;
      }
      buffer.resize(capacity);
      buffer.shrink_to_fit();
      num_values_including_soft_deleted =
          std::min(num_values_including_soft_deleted, capacity);
    }
  }

  /** Push new data to the buffer.
   * If the buffer is full, the oldest data will be overwritten. This also
   * means, that if the data is larger than the buffer capacity, only the last
   * capacity values will be stored.
   * @param data Data to be pushed into the buffer.
   */
  void push(std::span<const T> data) {
    if (data.size() >= buffer.size()) {
      _index_end += data.size();
      _index_begin = _index_end - buffer.size();
      buffer_index_end = buffer.size();
      std::ranges::copy(data.last(buffer.size()), buffer.begin());
      num_values_including_soft_deleted = buffer.size();
    } else {
      const auto size_before = size();
      const auto size_after_notrim = size_before + data.size();
      const auto size_after_trim = std::min(size_after_notrim, buffer.size());
      buffer_index_end += data.size();
      if (buffer_index_end > buffer.size())
        buffer_index_end -= buffer.size();
      _index_end += data.size();
      _index_begin = _index_end - size_after_trim;

      const auto num_chunk_2 = std::min(data.size(), buffer_index_end);
      auto chunk_2 = data.last(num_chunk_2);

      const auto num_chunk_1 = data.size() - num_chunk_2;
      auto chunk_1 = data.first(num_chunk_1);

      auto it_chunk_2 =
          std::ranges::next(buffer.begin(), buffer_index_end - num_chunk_2);
      auto it_chunk_1 = std::ranges::prev(buffer.end(), num_chunk_1);

      std::ranges::copy(chunk_1, it_chunk_1);
      std::ranges::copy(chunk_2, it_chunk_2);
      num_values_including_soft_deleted = std::min(
          num_values_including_soft_deleted + data.size(), buffer.size());
    }
  }

  /** Push another buffer into this buffer.
   * @param other Other buffer to push into this buffer.
   */
  void push(const CircularBuffer<T> other) {
    auto [chunk1, chunk2] = other.obtain_all();
    push(chunk1);
    push(chunk2);
  }

  /** Obtain data from the beginning of the buffer.
   * @note soft-deleted values can not be obtained via this function.
   * @param data Target memory, where to store the data. If there is enough data
   * in the buffer, the whole array will be filled, if not, just the available
   * data will be copied (starting at the beginning).
   * @return Number of values, which have been copied into data.
   */
  std::size_t obtain_first(std::span<T> data) const {
    const auto i = compute_chunk_indices();
    const auto num_of_chunk1 = std::min(i.num_chunk1(), data.size());

    std::ranges::copy(i.chunk1(buffer).first(num_of_chunk1), data.begin());
    if (num_of_chunk1 < data.size()) {
      const auto num_of_chunk2 =
          std::min(i.num_chunk2(), data.size() - num_of_chunk1);
      std::ranges::copy(i.chunk2(buffer).first(num_of_chunk2),
                        std::ranges::next(data.begin(), num_of_chunk1));
      return num_of_chunk1 + num_of_chunk2;
    }

    return num_of_chunk1;
  }

  /** Obtain data from the end of the buffer.
   * @param data Target memory, where to store the data. If there is enough data
   * in the buffer, the whole array will be filled, if not, just the available
   * data at the end will be copied.
   * @param include_soft_deleted Soft deleted values are values, which have been
   *   dropped, but are still in memory.
   * @return Number of values, which have been copied into data.
   */
  std::size_t obtain_last(std::span<T> data,
                          const bool include_soft_deleted = false) const {
    const auto i = compute_chunk_indices(include_soft_deleted);
    const auto num_of_chunk2 = std::min(i.num_chunk2(), data.size());
    const auto num_of_chunk1 =
        num_of_chunk2 < data.size()
            ? std::min(i.num_chunk1(), data.size() - num_of_chunk2)
            : std::size_t{0};

    std::ranges::copy(i.chunk2(buffer).last(num_of_chunk2),
                      data.begin() +
                          static_cast<std::ptrdiff_t>(num_of_chunk1));
    if (num_of_chunk1 > 0) {
      std::ranges::copy(i.chunk1(buffer).last(num_of_chunk1), data.begin());
    }

    return num_of_chunk1 + num_of_chunk2;
  }

  /** Obtain all values currently stored in the buffer.
   * @param include_soft_deleted Soft deleted values are values, which have been
   *   dropped, but are still in memory.
   * @return pair with two array, where the values of the second second array
   * follows the data of the first.
   */
  std::pair<std::span<const T>, std::span<const T>>
  obtain_all(const bool include_soft_deleted = false) const {
    const auto i = compute_chunk_indices(include_soft_deleted);
    return {i.chunk1(buffer), i.chunk2(buffer)};
  }

  /** Drop values from the buffer.
   * @param num_drop How many values to drop the buffer (always the oldest
   * values will be dropped). If this value is larger than the buffer contains
   * values, all data from the buffer will be dropped.
   * @param clear_soft_deleted_values If true, we really invalidate old memory,
   * such that it cannot be obtained later on in obtain...() with the
   * include_soft_deleted argument.
   * @return Number of values, which have been dropped.
   */
  std::size_t drop(const std::size_t num_drop,
                   const bool clear_soft_deleted_values = false) {
    const auto num_drop_resolved = std::min(num_drop, size());
    _index_begin += num_drop_resolved;
    if (clear_soft_deleted_values)
      num_values_including_soft_deleted = size(/*include_soft_deleted=*/false);
    return num_drop_resolved;
  }

  /** Number of currently stored values. */
  std::size_t size(const bool include_soft_deleted = false) const {
    return include_soft_deleted ? num_values_including_soft_deleted
                                : _index_end - _index_begin;
  }

  /** Absolute index of the first data point in the buffer (included).
   * With each `push(...)`, the absolute data counter will be increased by
   * the size of the input buffer. `index_begin()` is this counter minus the
   * buffer size. Note that after calling `reset()`, also absolute index is
   * reset to 0.
   */
  std::size_t index_begin() const { return _index_begin; }

  /** Absolute index of the after the last data point in the buffer (excluded).
   * With each `push`, the counter absolute data counter will be increased by
   * the size of the input buffer. `index_end()` returns the value of this
   * counter. Note that after calling `reset()`, this absolut index is reset to
   * 0.
   */
  std::size_t index_end() const { return _index_end; }

  /** Capacity of the buffer. */
  std::size_t capacity() const { return buffer.size(); }

  /** Check if buffer is empty. */
  bool empty() const { return _index_begin == _index_end; }

private:
  ChunkIndices
  compute_chunk_indices(const bool include_soft_deleted = false) const {
    const auto _size = size(include_soft_deleted);

    const auto chunk2_end = buffer_index_end;
    const auto chunk2_begin =
        _size < buffer_index_end ? buffer_index_end - _size : 0;

    const auto chunk1_end = buffer.size();
    const auto num_chunk1 =
        buffer_index_end < _size ? _size - buffer_index_end : 0;
    const auto chunk1_begin = chunk1_end - num_chunk1;

    return {chunk1_begin, chunk1_end, chunk2_begin, chunk2_end};
  }

  /** Absolute index of first data point. */
  std::size_t _index_begin{0};
  /** Absolute index behind last data point. */
  std::size_t _index_end{0};
  /** Index in `buffer` where the first data point is located. */
  std::size_t buffer_index_end{0};
  /** Total number of values including soft-deleted ones.
   * This includes soft-deleted values before  _index_begin, which have
   * been dropped, but still are intact).
   */
  std::size_t num_values_including_soft_deleted{0};

  /** Buffer, where we store data. */
  std::vector<T> buffer;
};

} // namespace pitchfinder

#endif
