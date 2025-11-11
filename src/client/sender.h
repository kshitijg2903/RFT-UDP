#pragma once
#include <string>
#include <vector>
#include <netinet/in.h>
#include "../common/logger.h"
#include "send_window.h"
#include "rtt.h"
#include "congestion.h"
#include "../common/timer.h"

extern bool transfer_failed_;

class Sender {
public:
  Sender(const std::string& file, const std::string& server_ip, uint16_t port,
         uint16_t conn_id, const std::string& out_log="");
  ~Sender();
  int run(); // returns 0 on success

private:
  void send_next_chunks();
  void handle_ack(const std::vector<char>& buf);
  void retransmit(uint32_t seq);

  int sock_{-1};
  sockaddr_in srv_{};
  std::string file_;
  uint64_t file_size_{0};
  uint32_t next_seq_{0};
  uint32_t next_offset_{0};
  uint16_t conn_id_{1};

  Logger log_;
  SendWindow win_;
  RttEstimator rtt_;
  CongestionControl cc_;
  TimerQueue timers_;

  uint64_t start_ms_{0};
  bool eof_seen_{false};
};
