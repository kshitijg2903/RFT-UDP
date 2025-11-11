#pragma once
#include <cstdint>

class RttEstimator {
public:
  RttEstimator();
  void note_sample(uint32_t rtt_ms);
  uint32_t rto_ms() const;
private:
  bool init_;
  double srtt_;
  double rttvar_;
};
