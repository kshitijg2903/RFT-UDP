#pragma once
#include <set>
#include <vector>
#include <cstdint>

class RecvWindow {
public:
  explicit RecvWindow(uint32_t capacity);
  bool mark_received(uint32_t seq, const std::vector<char>& data, std::vector<char>& out_to_write);
  uint32_t next_expected() const { return base_; }
  uint32_t advertised_win() const;
  std::vector<std::pair<uint32_t,uint32_t>> sack_ranges(uint32_t max_blocks) const;
private:
  uint32_t cap_;
  uint32_t base_{0};
  std::set<uint32_t> have_;
  // For simplicity, we temporarily stash payloads to write only when contiguous:
  std::unordered_map<uint32_t, std::vector<char>> stash_;
};
