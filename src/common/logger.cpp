#include "logger.h"
#include <chrono>
#include <ctime>
#include <iostream>
Logger::Logger(const std::string& prefix, const std::string& file): prefix_(prefix){
  if (!file.empty()) { ofs_.open(file, std::ios::app); to_file_ = ofs_.is_open(); }
}
Logger::~Logger(){ if (ofs_.is_open()) ofs_.close(); }
void Logger::print(const char* level, const std::string& msg){
  using clk=std::chrono::system_clock;
  auto t=clk::to_time_t(clk::now());
  char buf[64]; strftime(buf,sizeof(buf),"%F %T", std::localtime(&t));
  std::string line = "["+std::string(level)+"] "+buf+" ["+prefix_+"] "+msg+"\n";
  std::lock_guard<std::mutex> lk(mu_);
  if (to_file_) { ofs_<<line; ofs_.flush(); }
  std::cerr<<line;
}
void Logger::info(const std::string& msg){ print("INFO", msg); }
void Logger::warn(const std::string& msg){ print("WARN", msg); }
void Logger::error(const std::string& msg){ print("ERROR", msg); }
