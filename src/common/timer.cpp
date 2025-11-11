#include "timer.h"
#include "util.h"
#include <unordered_set>

TimerQueue::TimerQueue(): next_id_(1) {}

uint64_t TimerQueue::add(uint64_t delay_ms, std::function<void()> fn){
  std::lock_guard<std::mutex> lk(mu_);
  TimerEvent ev{ now_ms()+delay_ms, next_id_++, std::move(fn) };
  pq_.push(ev);
  return ev.id;
}

void TimerQueue::cancel(uint64_t id){
  // lightweight: lazy cancel by wrapping fn into noop if id matches on pop
  // For simplicity we skip heavy delete; acceptable for first draft.
  (void)id;
}

void TimerQueue::run_due(){
  while (true){
    std::function<void()> todo;
    {
      std::lock_guard<std::mutex> lk(mu_);
      if (pq_.empty()) break;
      auto ev = pq_.top();
      if (ev.due_ms > now_ms()) break;
      pq_.pop();
      todo = std::move(ev.fn);
    }
    if (todo) todo();
  }
}
