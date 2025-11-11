#include "recv_window.h"
#include <unordered_map>
#include <algorithm>

RecvWindow::RecvWindow(uint32_t capacity): cap_(capacity) {}

bool RecvWindow::mark_received(uint32_t seq, const std::vector<char>& data, std::vector<char>& out_to_write){
  if (seq < base_) return false; // already delivered
  if (have_.count(seq)==0){
    have_.insert(seq);
    // store payload
    stash_[seq] = data;
  }
  // deliver contiguous from base_
  bool wrote=false;
  while (have_.count(base_)){
    auto it = stash_.find(base_);
    if (it != stash_.end()){
      out_to_write.insert(out_to_write.end(), it->second.begin(), it->second.end());
      stash_.erase(it);
      wrote=true;
    }
    have_.erase(base_);
    base_++;
  }
  return wrote;
}

uint32_t RecvWindow::advertised_win() const{
  // simplistic: capacity minus buffered
  uint32_t buf = (uint32_t)(stash_.size());
  if (buf >= cap_) return 0;
  return cap_ - buf;
}

std::vector<std::pair<uint32_t,uint32_t>> RecvWindow::sack_ranges(uint32_t max_blocks) const{
  std::vector<uint32_t> v(have_.begin(), have_.end());
  std::vector<std::pair<uint32_t,uint32_t>> out;
  uint32_t i=0;
  while (i<v.size() && out.size()<max_blocks){
    uint32_t s=v[i], e=v[i];
    i++;
    while (i<v.size() && v[i]==e+1){ e=v[i]; i++; }
    if (e >= base_){ // only above cumulative
      out.push_back({s,e});
    }
  }
  return out;
}
