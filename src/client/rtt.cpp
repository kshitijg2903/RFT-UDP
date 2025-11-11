#include "rtt.h"
#include "../common/constants.h"
#include <algorithm>

RttEstimator::RttEstimator(): init_(false), srtt_(0), rttvar_(0) {}

void RttEstimator::note_sample(uint32_t rtt_ms){
  if (!init_) {
    srtt_ = rtt_ms;
    rttvar_ = rtt_ms/2.0;
    init_ = true;
  } else {
    double alpha = 1.0/8.0;
    double beta  = 1.0/4.0;
    double err = rtt_ms - srtt_;
    srtt_ += alpha * err;
    rttvar_ = (1 - beta) * rttvar_ + beta * std::abs(err);
  }
}

uint32_t RttEstimator::rto_ms() const{
  if (!init_) return Cfg::INITIAL_RTO_MS;
  double rto = srtt_ + std::max(100.0, 4.0 * rttvar_);
  if (rto < Cfg::RTO_MIN_MS) rto = Cfg::RTO_MIN_MS;
  if (rto > Cfg::RTO_MAX_MS) rto = Cfg::RTO_MAX_MS;
  return static_cast<uint32_t>(rto);
}
