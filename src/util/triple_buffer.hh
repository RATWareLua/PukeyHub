#pragma once
#include <array>
#include <atomic>
#include <utility>

namespace pukey::util {

// The latest value from one writer to one reader, without locks and without waiting.
template <typename T>
class TripleBuffer {
 public:
  void publish(T value) {
    slots_[back_] = std::move(value);
    back_ = shared_.exchange(back_ | kFresh, std::memory_order_acq_rel) & kIndex;
  }

  // The reference is valid until the next call of latest().
  [[nodiscard]] const T& latest() {
    if ((shared_.load(std::memory_order_relaxed) & kFresh) != 0) {
      front_ = shared_.exchange(front_, std::memory_order_acq_rel) & kIndex;
    }
    return slots_[front_];
  }

 private:
  static constexpr unsigned kIndex = 3;
  static constexpr unsigned kFresh = 4;

  std::array<T, 3> slots_{};
  std::atomic<unsigned> shared_ = 1;
  unsigned back_ = 0;   // writer only
  unsigned front_ = 2;  // reader only
};

}  // namespace pukey::util
