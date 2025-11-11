#include "receiver.h"
#include "../common/constants.h"
#include "../common/packet.h"
#include "../common/util.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>

Receiver::Receiver(const std::string& out_file, uint16_t port, uint16_t conn_id, const std::string& log_file)
  : conn_id_(conn_id), out_file_(out_file), log_("SERVER", log_file), rw_(Cfg::RECV_BUFFER_SIZE) {

  sock_ = socket(AF_INET, SOCK_DGRAM, 0);
  if (sock_ < 0) { perror("socket"); throw std::runtime_error("socket failed"); }
  sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_port=htons(port); addr.sin_addr.s_addr=INADDR_ANY;
  if (bind(sock_, (sockaddr*)&addr, sizeof(addr))<0){ perror("bind"); throw std::runtime_error("bind failed"); }

  log_.info("Listening on port "+std::to_string(port));
}

Receiver::~Receiver(){ if (sock_>=0) close(sock_); }

void Receiver::on_data(const std::vector<char>& buf, const sockaddr_in& client, socklen_t clen){
  Packet p = deserialize(buf);
  if ((PType)p.hdr.type == PType::SYN){ /* optional handshake */ return; }
  if ((PType)p.hdr.type == PType::DATA){
    std::vector<char> to_write;
    bool wrote = rw_.mark_received(p.hdr.seq, p.payload, to_write);
    if (wrote && !to_write.empty()){
      write_file_append(out_file_, to_write);
      log_.info("Wrote contiguous data. next_expected="+std::to_string(rw_.next_expected()));
    }
    last_client_ = client; have_client_ = true;
    send_ack(client, clen);
  }
  if ((PType)p.hdr.type == PType::FIN){
    if (have_client_) send_ack(client, clen);
    log_.info("Transfer complete. File: "+out_file_);
  }
}

void Receiver::send_ack(const sockaddr_in& client, socklen_t clen){
  Packet a; a.hdr.ver=1; a.hdr.type=(uint8_t)PType::ACK; a.hdr.conn_id=conn_id_;
  a.hdr.seq=0; a.hdr.ack=rw_.next_expected(); a.hdr.win=rw_.advertised_win();
  auto ranges = rw_.sack_ranges(Cfg::MAX_SACK_BLOCKS);
  a.hdr.sack_cnt = (uint8_t)std::min<size_t>(ranges.size(), Cfg::MAX_SACK_BLOCKS);
  for (size_t i=0;i<a.hdr.sack_cnt;i++){ a.sacks.push_back({ranges[i].first, ranges[i].second}); }
  a.hdr.len=0;
  auto b = serialize(a);
  sendto(sock_, b.data(), b.size(), 0, (sockaddr*)&client, clen);
}

int Receiver::run(){
  std::vector<char> buf(2048);
  sockaddr_in cli{}; socklen_t clen=sizeof(cli);
  while (true){
    ssize_t n = recvfrom(sock_, buf.data(), buf.size(), 0, (sockaddr*)&cli, &clen);
    if (n > 0){
      std::vector<char> v(buf.begin(), buf.begin()+n);
      try { on_data(v, cli, clen); } catch(...) {}
    }
  }
  return 0;
}
