#pragma once
#include <cstdint>
#include <vector>

// Packet types
enum class PType : uint8_t { DATA=0, ACK=1, SYN=2, FIN=3 };

// Wire header (network byte order when serialized)
struct Header {
  uint8_t  ver;        // 1
  uint8_t  type;       // PType
  uint16_t conn_id;    // connection id
  uint32_t seq;        // data chunk index (0..)
  uint32_t ack;        // next expected at receiver
  uint32_t win;        // advertised recv window (chunks)
  uint8_t  sack_cnt;   // number of SACK ranges
  uint16_t len;        // payload length
};

// SACK block [start, end] inclusive in chunk indexes
struct SackBlock {
  uint32_t start;
  uint32_t end;
};

struct Packet {
  Header hdr{};
  std::vector<SackBlock> sacks; // up to Cfg::MAX_SACK_BLOCKS
  std::vector<char> payload;
};

// Serialization
std::vector<char> serialize(const Packet& p);
Packet deserialize(const std::vector<char>& buf);
