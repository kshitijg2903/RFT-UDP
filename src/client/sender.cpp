#include "sender.h"
#include "../common/packet.h"
#include "../common/constants.h"
#include "../common/util.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <fstream>
#include <algorithm>
#include <unordered_map>

#define MAX_RETRIES 10
bool transfer_failed_ = false;

Sender::Sender(const std::string& file, const std::string& server_ip, uint16_t port,
               uint16_t conn_id, const std::string& out_log)
  : file_(file), conn_id_(conn_id), log_("CLIENT", out_log), win_(Cfg::SEND_WINDOW_SIZE) {

  sock_ = socket(AF_INET, SOCK_DGRAM, 0);
  if (sock_ < 0) { perror("socket"); throw std::runtime_error("socket failed"); }

  srv_.sin_family = AF_INET;
  srv_.sin_port = htons(port);
  inet_pton(AF_INET, server_ip.c_str(), &srv_.sin_addr);

  // non-blocking for select loop
  int flags = fcntl(sock_, F_GETFL, 0);
  fcntl(sock_, F_SETFL, flags | O_NONBLOCK);

  // file size
  std::ifstream ifs(file_, std::ios::binary | std::ios::ate);
  if (!ifs) throw std::runtime_error("open file failed");
  file_size_ = static_cast<uint64_t>(ifs.tellg());
}

Sender::~Sender(){ if (sock_>=0) close(sock_); }

void Sender::send_next_chunks(){
  while (win_.can_send_more(cc_.cwnd()) && !eof_seen_){
    bool eof=false;
    auto dat = read_file_chunked(file_, next_offset_, Cfg::MSS, eof);
    Chunk c; c.seq = next_seq_; c.data = std::move(dat); c.st = ChunkState::INFLIGHT; c.sent_at_ms = now_ms();
    win_.insert(c);

    Packet p; p.hdr.ver=1; p.hdr.type=(uint8_t)PType::DATA; p.hdr.conn_id=conn_id_;
    p.hdr.seq=c.seq; p.hdr.ack=0; p.hdr.win=0; p.hdr.sack_cnt=0; p.hdr.len = c.data.size();
    p.payload = c.data;

    auto bytes = serialize(p);
    sendto(sock_, bytes.data(), bytes.size(), 0, (sockaddr*)&srv_, sizeof(srv_));
    log_.info("DATA sent seq="+std::to_string(c.seq)+", len="+std::to_string(p.hdr.len));

    // schedule retransmission timer
    auto seq = c.seq;
    uint32_t rto = rtt_.rto_ms();
    timers_.add(rto, [this, seq]{ this->retransmit(seq); });

    next_seq_++;
    next_offset_ += p.hdr.len;
    eof_seen_ = eof;
    if (p.hdr.len==0) break; // EOF
  }
}

void Sender::handle_ack(const std::vector<char>& buf){
  Packet ackp = deserialize(buf);
  if ((PType)ackp.hdr.type != PType::ACK) return;

  uint32_t cum = ackp.hdr.ack;       // next expected at receiver
  // mark chunks < cum as ACKED
  for (uint32_t s = win_.base_seq(); s < cum; ++s){
    if (auto* ch = win_.get(s)) {
      if (ch->st != ChunkState::ACKED) {
        ch->st = ChunkState::ACKED;
        uint32_t sample = (uint32_t)(now_ms() - ch->sent_at_ms);
        rtt_.note_sample(sample);
      }
    }
  }
  // SACK: mark received ranges
  for (auto& sb : ackp.sacks){
    for (uint32_t s=sb.start; s<=sb.end; ++s){
      if (auto* ch = win_.get(s)) {
        if (ch->st != ChunkState::ACKED) {
          ch->st = ChunkState::ACKED;
        }
      }
    }
  }
  win_.advance_base(cum);
  cc_.on_ack(1);
}

void Sender::retransmit(uint32_t seq){
  auto* ch = win_.get(seq);
  if (!ch) return;                       // already removed
  if (ch->st == ChunkState::ACKED) return;

  // Track retry count
  static std::unordered_map<uint32_t, int> retries_;
  retries_[seq]++;

  if (retries_[seq] > MAX_RETRIES) {
    log_.error("Packet " + std::to_string(seq) + " failed after max retries (" + std::to_string(MAX_RETRIES) + ")");
    transfer_failed_ = true;
    return;
  }

  Packet p; p.hdr.ver=1; p.hdr.type=(uint8_t)PType::DATA; p.hdr.conn_id=conn_id_;
  p.hdr.seq=seq; p.hdr.ack=0; p.hdr.win=0; p.hdr.sack_cnt=0; p.hdr.len = ch->data.size();
  p.payload = ch->data;

  auto bytes = serialize(p);
  sendto(sock_, bytes.data(), bytes.size(), 0, (sockaddr*)&srv_, sizeof(srv_));
  log_.warn("RETX seq="+std::to_string(seq)+" rto="+std::to_string(rtt_.rto_ms()));
  ch->sent_at_ms = now_ms();

  // re-arm timer
  timers_.add(rtt_.rto_ms(), [this, seq]{ this->retransmit(seq); });
}

int Sender::run(){
  start_ms_ = now_ms();
  log_.info("Starting send file size="+std::to_string(file_size_));
  // Prime sender
  send_next_chunks();

  sockaddr_in from{}; socklen_t fromlen=sizeof(from);
  std::vector<char> buf(2048);

  while (true){
    if (transfer_failed_) {
      log_.error("Transfer aborted: exceeded max retries for one or more packets.");
      return -1;
    }

    // poll acks
    fd_set rfds; FD_ZERO(&rfds); FD_SET(sock_, &rfds);
    timeval tv { (int)0, (int) (Cfg::CLIENT_SOCKET_TIMEOUT_MS*1000) };
    int rv = select(sock_+1, &rfds, nullptr, nullptr, &tv);
    if (rv > 0 && FD_ISSET(sock_, &rfds)){
      ssize_t n = recvfrom(sock_, buf.data(), buf.size(), 0, (sockaddr*)&from, &fromlen);
      if (n > 0){
        std::vector<char> v(buf.begin(), buf.begin()+n);
        try { handle_ack(v); } catch(...) {}
      }
    }

    // fire timers
    timers_.run_due();

    // send more if room
    send_next_chunks();

    // exit condition: EOF seen and all acked
    if (eof_seen_ && win_.inflight()==0){
      // send FIN (optional)
      Packet fin; fin.hdr.ver=1; fin.hdr.type=(uint8_t)PType::FIN; fin.hdr.conn_id=conn_id_;
      fin.hdr.seq=next_seq_; fin.hdr.len=0; fin.hdr.ack=0; fin.hdr.win=0; fin.hdr.sack_cnt=0;
      auto b = serialize(fin);
      sendto(sock_, b.data(), b.size(), 0, (sockaddr*)&srv_, sizeof(srv_));
      log_.info("Completed file transfer.");
      return 0;
    }
  }
}
