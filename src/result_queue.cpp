#include "pitchfinder/result_queue.h"
#include "pitchfinder/pitch_finder.h"
#include <atomic>
#include <cstddef>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <vector>

namespace pitchfinder {

ResultQueue::Arena::Arena(const std::size_t capacity) {
  arena.reserve(capacity);
}

ResultQueue::Arena::~Arena() {
  std::lock_guard lk(mutex);
  for (auto e : arena) {
    delete e;
  }
}

ResultQueue::ResultPtrControl *ResultQueue::Arena::get() {
  std::lock_guard lk(mutex);
  if (arena.empty()) {
    return new ResultQueue::ResultPtrControl();
  }

  auto r = arena.back();
  arena.pop_back();
  ++r->count;
  return r;
}

void ResultQueue::Arena::recycle(ResultPtrControl *control) {
  std::lock_guard lk(mutex);
  if (arena.size() == arena.capacity()) {
    delete control;
  } else {
    arena.push_back(control);
  }
}

ResultQueue::ResultPtr::ResultPtr(
    const std::shared_ptr<ResultQueue::Arena> &arena)
    : arena(arena), control(arena->get()) {}

ResultQueue::ResultPtr::ResultPtr(const ResultPtr &element) {
  control = element.control;
  if (control != nullptr) {
    ++control->count;
    arena = element.arena;
  }
}

ResultQueue::ResultPtr &
ResultQueue::ResultPtr::operator=(const ResultPtr &element) {
  if (this == &element)
    return *this;

  if (control != nullptr) {
    const auto count_prev = control->count.fetch_sub(1);

    if (count_prev == 1) {
      if (auto a = arena.lock()) {
        a->recycle(control);
      } else {
        delete control;
      }
    }
  }

  control = element.control;
  if (control != nullptr) {
    ++control->count;
  }
  arena = element.arena;

  return *this;
}

ResultQueue::ResultPtr::operator bool() { return control != nullptr; }

ResultQueue::ResultPtr::~ResultPtr() {
  if (control != nullptr) {
    const auto count_prev = control->count.fetch_sub(1);

    if (count_prev == 1) {
      if (auto a = arena.lock()) {
        a->recycle(control);
      } else {
        delete control;
      }
    }
  }
}

PitchFinder::Result *ResultQueue::ResultPtr::operator->() {
  assert(control != nullptr);
  return &control->result;
}
PitchFinder::Result *ResultQueue::ResultPtr::operator->() const {
  assert(control != nullptr);
  return &(control->result);
}
PitchFinder::Result &ResultQueue::ResultPtr::operator*() {
  assert(control != nullptr);
  return control->result;
}
const PitchFinder::Result &ResultQueue::ResultPtr::operator*() const {
  assert(control != nullptr);
  return control->result;
}

ResultQueue::ResultQueue(const std::size_t capacity)
    : arena(std::make_shared<Arena>(capacity)), queue(capacity) {}

void ResultQueue::clear() {
  std::lock_guard lk(mutex);
  for (std::size_t i = 0; i < _size; ++i) {
    auto idx = _index0 + i;
    if (idx >= queue.size())
      idx -= queue.size();
    queue[idx] = ResultPtr();
  }
  _index0 = 0;
  _size = 0;
}

std::size_t ResultQueue::size() const {
  std::lock_guard lk(mutex);
  return _size;
}

ResultQueue::~ResultQueue() { abort_pop(); }

ResultQueue::ResultPtr ResultQueue::create() const {
  // no locking required since arena has own lock
  return {arena};
}

void ResultQueue::push(const ResultPtr &element) {
  std::unique_lock lk(mutex);
  if (_size == queue.size()) {
    queue[_index0] = element;
    ++_index0;
    if (_index0 == _size)
      _index0 = 0;
  } else {
    auto i = _index0 + _size;
    if (i >= queue.size())
      i -= queue.size();
    queue[i] = element;
    ++_size;
  }
  lk.unlock();
  cv.notify_all();
}

// ResultQueue::ResultPtr ResultQueue::pop() {
//   std::lock_guard lk(mutex);
//   assert(_size > 0);
//
//   auto i = _index0;
//   ++_index0;
//   --_size;
//   if (_index0 == queue.size())
//     _index0 -= queue.size();
//   auto r = queue[i];
//   queue[i] = ResultPtr();
//   return r;
// }

ResultQueue::ResultPtr ResultQueue::pop() {
  std::unique_lock lock(mutex);

  cv.wait(lock, [this] { return _size > 0 || abort_pop_flag; });

  ResultPtr result;

  if (_size > 0) {
    auto i = _index0;
    ++_index0;
    --_size;
    if (_index0 == queue.size())
      _index0 -= queue.size();
    result = queue[i];
    queue[i] = ResultPtr();
  }

  abort_pop_flag = false;
  return result;
}

void ResultQueue::abort_pop() {
  std::unique_lock lk(mutex);
  abort_pop_flag = true;
  lk.unlock();
  cv.notify_all();
}

} // namespace pitchfinder
