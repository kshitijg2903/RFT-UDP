#include "receiver.h"
#include "../common/constants.h"
#include <iostream>

int main(int argc, char** argv){
  if (argc < 2){
    std::cerr<<"Usage: rft-server <output_file> [port=9000]\n";
    return 1;
  }
  std::string out = argv[1];
  uint16_t port = (argc>=3) ? static_cast<uint16_t>(std::stoi(argv[2])) : Cfg::DEFAULT_PORT;
  try {
    Receiver r(out, port, /*conn_id*/1);
    return r.run();
  } catch(const std::exception& e){
    std::cerr<<"Error: "<<e.what()<<"\n";
    return 2;
  }
}
