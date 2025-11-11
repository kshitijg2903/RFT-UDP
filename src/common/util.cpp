#include "util.h"
#include <chrono>
#include <fstream>
#include <stdexcept>

uint64_t now_ms(){
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

std::string ip_port_str(const std::string& ip, uint16_t port){
  return ip + ":" + std::to_string(port);
}

std::vector<char> read_file_chunked(const std::string& path, size_t offset, size_t len, bool& eof){
  std::ifstream ifs(path, std::ios::binary);
  if (!ifs) throw std::runtime_error("Failed to open file: "+path);
  ifs.seekg(0, std::ios::end);
  size_t size = static_cast<size_t>(ifs.tellg());
  if (offset >= size) { eof=true; return {}; }
  size_t n = std::min(len, size - offset);
  std::vector<char> buf(n);
  ifs.seekg(offset, std::ios::beg);
  ifs.read(buf.data(), n);
  eof = (offset + n >= size);
  return buf;
}

void write_file_append(const std::string& path, const std::vector<char>& data){
  std::ofstream ofs(path, std::ios::binary | std::ios::app);
  if (!ofs) throw std::runtime_error("Failed to open out file: "+path);
  ofs.write(data.data(), data.size());
}
