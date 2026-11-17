#ifndef PITCHFINDER_RESULT_QUEUE_h
#define PITCHFINDER_RESULT_QUEUE_h

#include "pitchfinder/pitch_finder.h"
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>

namespace pitchfinder {

/** Thread-safe queue for pitchfinder::Result with own memory management.
 * This fifo queue is a bit specific:
 * - Thread-safe.
 * - It manages its own memory. Basically this means that if an result
 *   goes out of scope, it will normally not be destructed but kept
 *   in a recycling buffer. Destruction takes place in the case where
 *   the recycling buffer is full.
 * Internally this works by returning nto the pitchfinder::Result itself, but a
 * special ResultPtr to it, which acts similar to a shared_ptr. If a reference
 * count becomes zero, it the allocated memory is put into a recycler buffer.
 */
class ResultQueue {
private:
  /** Control block of ResultPtr, containing storage and reference counts. */
  struct ResultPtrControl {
    /** Here the result is actually stored. */
    PitchFinder::Result result{};
    /** Reference count. */
    std::atomic_size_t count{1};
  };

  /** Memory arena, which handles the memory. */
  struct Arena {
    /** Constructor with max capacity.
     * @param capacity How many results can be kept in the recycler buffer.
     */
    Arena(std::size_t capacity);
    /** Destructor. */
    ~Arena();
    /** Get new memory.
     * @note This will either be recycled memory if available, else new memory.
     * @return Memory. This must be destructed, either by passing it back to
     * this class via the `recycle`-method or by calling `delete ...`.
     */
    ResultPtrControl *get();
    /** Recycle memory, which is not needed anymore.
     * @param element Memory to recycle. Do **not** delete this outside this
     *   class after passing it here. Memory will be handled by this arena now.
     */
    void recycle(ResultPtrControl *element);

    /** Mutex to protect accesses to the arena. */
    std::mutex mutex;
    /** Buffer for memory, which can be reused. */
    std::vector<ResultPtrControl *> arena;
  };

public:
  /** Reference-counting pointer around `pitchfinder::Result`. */
  class ResultPtr {
  public:
    /** Constructor for empty pointer. */
    ResultPtr() = default;

    /** Copy constructor.
     * This will only copy this class, not the content it points to (behaves
     * similar to shared_ptr).
     * @param element Element to be copied.
     */
    ResultPtr(const ResultPtr &element);
    /** Destructor. */
    ~ResultPtr();
    /** Copy assignment.
     * This will only copy this class, not the content it points to (behaves
     * similar to shared_ptr).
     * @param element Element to be copied.
     * @return Copied element.
     */
    ResultPtr &operator=(const ResultPtr &element);

    /** Check if this class points to an object or if its null.
     * @return false if underlying pointer is nullptr, true if object can be
     *   accessed.
     */
    operator bool();

    /** Dereference pointer (read-write). */
    PitchFinder::Result *operator->();
    /** Dereference pointer (read-only). */
    PitchFinder::Result *operator->() const;
    /** Dereference pointer (read-write). */
    PitchFinder::Result &operator*();
    /** Dereference pointer (read-only). */
    const PitchFinder::Result &operator*() const;

  private:
    friend class ResultQueue;

    /** Constructor, which allocates memory with help of arena.
     * @param arena Memory arena which provides the memory.
     */
    ResultPtr(const std::shared_ptr<Arena> &arena);

    /** Memory arena, which is can be used to recycle contained memory.
     * If the arena is not available anymore, the `control`-pointer will be
     * freed directly in the destructor.
     */
    std::weak_ptr<Arena> arena;
    /** Control block, storing result and reference count. */
    mutable ResultPtrControl *control{nullptr};
  };

  /** Constructor.
   * @param capacity Maximum number of elements in this queue. If queue is full
   * and another element is pushed, the oldest will be removed.
   */
  ResultQueue(std::size_t capacity);

  /** Destructor. */
  ~ResultQueue();

  /** Clear result queue. */
  void clear();

  /** Number of elements currently stored in this queue. */
  std::size_t size() const;
  /** Generate a new result, which is not yet in the queue. */
  ResultPtr create() const;
  /** Push a new result into the queue.
   * After pushing, you can continue using the element since it will not be
   * destroyed until all instances go out of scope. However, you probably do not
   * want to modify the element after pushing.
   */
  void push(const ResultPtr &element);

  /** Remove element from the queue.
   * If currently no element is available, this will block. Call `abort_pop()`
   * from another thread to make this return.
   * @return Removed element or empty pointer if `abort_pop()` was called.
   */
  ResultPtr pop();

  /** This will make blocking `pop()`-calls return immediately. */
  void abort_pop();

private:
  /** Mutex protecting the class internals. */
  mutable std::mutex mutex;
  /** Buffer, which contains the queue element. */
  std::vector<ResultPtr> queue;
  /** Currently stored number of elements in the queue. */
  std::size_t _size{0};
  /** Index of first element, which is currently stored in the queue. */
  std::size_t _index0{0};
  /** Memory arena, which provides memory for new queue elements.
   * This also is used for recycling memory.
   */
  std::shared_ptr<Arena> arena;

  bool abort_pop_flag{false};
  std::condition_variable cv;
};

} // namespace pitchfinder

#endif
