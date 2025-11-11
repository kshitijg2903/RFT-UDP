#pragma once
#include <string>
#include <mutex>
#include <fstream>
#include <atomic>

class Logger {
public:
  explicit Logger(const std::string& prefix="", const std::string& file="");
  ~Logger();
  void info(const std::string& msg);
  void warn(const std::string& msg);
  void error(const std::string& msg);
private:
  void print(const char* level, const std::string& msg);
  std::string prefix_;
  std::mutex mu_;
  std::ofstream ofs_;
  std::atomic<bool> to_file_{false};
};
