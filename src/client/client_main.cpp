#include "sender.h"
#include "../common/constants.h"
#include <iostream>

int main(int argc, char** argv){
  if (argc < 3){
    std::cerr<<"Usage: rft-client <server_ip> <file_path> [port=9000]\n";
    return 1;
  }
  std::string ip = argv[1];
  std::string file = argv[2];
  uint16_t port = (argc>=4) ? static_cast<uint16_t>(std::stoi(argv[3])) : Cfg::DEFAULT_PORT;

  try {
    Sender s(file, ip, port, /*conn_id*/1);
    return s.run();
  } catch(const std::exception& e){
    std::cerr<<"Error: "<<e.what()<<"\n";
    return 2;
  }
}
