#pragma once
#include <cstdint>

namespace Cfg {
  constexpr uint16_t DEFAULT_PORT = 9000;
  constexpr uint32_t MAX_SACK_BLOCKS = 8;
  constexpr uint32_t MAX_PACKET_SIZE = 1200;     // bytes (<= MTU)
  constexpr uint32_t HEADER_MAX_SIZE = 64;       // conservative
  constexpr uint32_t MSS = MAX_PACKET_SIZE - HEADER_MAX_SIZE; // payload per DATA
  constexpr uint32_t SEND_WINDOW_SIZE = 128;     // chunks in-flight limit
  constexpr uint32_t RECV_BUFFER_SIZE = 512;     // chunks buffered out-of-order
  constexpr uint32_t ACK_DELAY_MS = 25;          // delayed ACK
  constexpr uint32_t INITIAL_RTO_MS = 300;       // initial RTO
  constexpr uint32_t RTO_MIN_MS = 100;           // lower bound
  constexpr uint32_t RTO_MAX_MS = 3000;          // upper bound
  constexpr uint32_t CLIENT_SOCKET_TIMEOUT_MS = 50; // select() poll
  constexpr uint32_t LOG_FLUSH_MS = 500;
}
