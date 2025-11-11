#include "send_window.h"
#include <algorithm>

SendWindow::SendWindow(uint32_t size): size_(size) {}

bool SendWindow::can_send_more(uint32_t cwnd) const{
  uint32_t inf = inflight();
  return inf < std::min(size_, cwnd);
}

uint32_t SendWindow::inflight() const{
  uint32_t n=0;
  for (auto& kv : map_) if (kv.second.st==ChunkState::INFLIGHT) n++;
  return n;
}

void SendWindow::insert(const Chunk& c){
  map_[c.seq] = c;
}

bool SendWindow::has(uint32_t seq) const{ return map_.count(seq)>0; }

Chunk* SendWindow::get(uint32_t seq){
  auto it = map_.find(seq);
  if (it==map_.end()) return nullptr;
  return &it->second;
}

void SendWindow::advance_base(uint32_t new_base){
  // erase acked below new_base
  std::vector<uint32_t> erase;
  for (auto& kv : map_) if (kv.first < new_base && kv.second.st==ChunkState::ACKED) erase.push_back(kv.first);
  for (auto s: erase) map_.erase(s);
  base_ = new_base;
}

std::vector<uint32_t> SendWindow::unacked_seqs() const{
  std::vector<uint32_t> v;
  for (auto& kv : map_) if (kv.second.st==ChunkState::INFLIGHT) v.push_back(kv.first);
  return v;
}
