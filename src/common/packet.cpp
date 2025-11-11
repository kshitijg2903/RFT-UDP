#include "packet.h"
#include "constants.h"
#include <arpa/inet.h>
#include <cstring>
#include <stdexcept>

static void put_u8(std::vector<char>& b, uint8_t v){ b.push_back(static_cast<char>(v)); }
static void put_u16(std::vector<char>& b, uint16_t v){ uint16_t n=htons(v); auto p=(char*)&n; b.insert(b.end(), p, p+2); }
static void put_u32(std::vector<char>& b, uint32_t v){ uint32_t n=htonl(v); auto p=(char*)&n; b.insert(b.end(), p, p+4); }

static uint8_t  get_u8 (const char*& p){ uint8_t v=(uint8_t)*p; p+=1; return v; }
static uint16_t get_u16(const char*& p){ uint16_t v; memcpy(&v,p,2); p+=2; return ntohs(v); }
static uint32_t get_u32(const char*& p){ uint32_t v; memcpy(&v,p,4); p+=4; return ntohl(v); }

std::vector<char> serialize(const Packet& p){
  std::vector<char> b; b.reserve(Cfg::HEADER_MAX_SIZE + p.payload.size());
  put_u8(b, p.hdr.ver);
  put_u8(b, p.hdr.type);
  put_u16(b, p.hdr.conn_id);
  put_u32(b, p.hdr.seq);
  put_u32(b, p.hdr.ack);
  put_u32(b, p.hdr.win);
  put_u8(b, p.hdr.sack_cnt);
  put_u16(b, p.hdr.len);

  uint8_t cnt = std::min<uint32_t>(p.sacks.size(), Cfg::MAX_SACK_BLOCKS);
  for (uint8_t i=0;i<cnt;i++){
    put_u32(b, p.sacks[i].start);
    put_u32(b, p.sacks[i].end);
  }
  // payload
  b.insert(b.end(), p.payload.begin(), p.payload.end());
  return b;
}

Packet deserialize(const std::vector<char>& buf){
  if (buf.size() < 1+1+2+4+4+4+1+2) throw std::runtime_error("short packet");
  Packet p; const char* cur = buf.data();
  p.hdr.ver      = get_u8(cur);
  p.hdr.type     = get_u8(cur);
  p.hdr.conn_id  = get_u16(cur);
  p.hdr.seq      = get_u32(cur);
  p.hdr.ack      = get_u32(cur);
  p.hdr.win      = get_u32(cur);
  p.hdr.sack_cnt = get_u8(cur);
  p.hdr.len      = get_u16(cur);

  uint32_t header_bytes = 1+1+2+4+4+4+1+2 + p.hdr.sack_cnt*8;
  if (buf.size() < header_bytes) throw std::runtime_error("bad sacks");
  p.sacks.reserve(p.hdr.sack_cnt);
  for (uint8_t i=0;i<p.hdr.sack_cnt;i++){
    SackBlock s{ get_u32(cur), get_u32(cur) };
    p.sacks.push_back(s);
  }
  size_t remaining = buf.size() - header_bytes;
  if (remaining < p.hdr.len) throw std::runtime_error("payload truncated");
  p.payload.assign(buf.begin()+header_bytes, buf.begin()+header_bytes + p.hdr.len);
  return p;
}
