#pragma once
#include <unordered_map>
#include <vector>
#include <cstdint>

enum class ChunkState { INFLIGHT, ACKED, PENDING, LOST };

struct Chunk {
  uint32_t seq;
  std::vector<char> data;
  uint64_t sent_at_ms{0};
  ChunkState st{ChunkState::PENDING};
};

class SendWindow {
public:
  explicit SendWindow(uint32_t size);
  bool can_send_more(uint32_t cwnd) const;
  uint32_t inflight() const;

  void insert(const Chunk& c);
  bool has(uint32_t seq) const;
  Chunk* get(uint32_t seq);

  uint32_t base_seq() const { return base_; }
  void advance_base(uint32_t new_base);
  std::vector<uint32_t> unacked_seqs() const;

private:
  uint32_t size_;
  uint32_t base_{0};
  std::unordered_map<uint32_t, Chunk> map_;
};
