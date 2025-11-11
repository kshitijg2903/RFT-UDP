#pragma once
#include <functional>
#include <queue>
#include <vector>
#include <cstdint>
#include <mutex>

struct TimerEvent {
  uint64_t due_ms;
  uint64_t id;
  std::function<void()> fn;
  bool operator<(const TimerEvent& o) const {
    // reverse for min-heap via priority_queue
    return due_ms > o.due_ms;
  }
};

class TimerQueue {
public:
  TimerQueue();
  uint64_t add(uint64_t delay_ms, std::function<void()> fn);
  void cancel(uint64_t id);
  void run_due(); // call periodically
private:
  std::priority_queue<TimerEvent> pq_;
  std::mutex mu_;
  uint64_t next_id_;
};
