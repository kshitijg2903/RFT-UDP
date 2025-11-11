#pragma once
#include <string>
#include <netinet/in.h>
#include "../common/logger.h"
#include "recv_window.h"

class Receiver {
public:
  Receiver(const std::string& out_file, uint16_t port, uint16_t conn_id, const std::string& log_file="");
  ~Receiver();
  int run();

private:
  void on_data(const std::vector<char>& buf, const sockaddr_in& client, socklen_t clen);
  void send_ack(const sockaddr_in& client, socklen_t clen);

  int sock_{-1};
  uint16_t conn_id_{1};
  std::string out_file_;
  Logger log_;
  RecvWindow rw_;
  sockaddr_in last_client_{};
  bool have_client_{false};
};
