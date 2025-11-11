#pragma once
#include <cstdint>

// Placeholder for Reno-lite later. For now fixed cwnd.
class CongestionControl {
public:
  CongestionControl(): cwnd_(64) {}      // chunks
  uint32_t cwnd() const { return cwnd_; }
  void on_ack(uint32_t /*acks*/){ /* TODO: Reno later */ }
  void on_loss(){ /* TODO: Reno later */ }
private:
  uint32_t cwnd_;
};
