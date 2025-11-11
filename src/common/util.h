#pragma once
#include <string>
#include <cstdint>
#include <vector>

uint64_t now_ms();
std::string ip_port_str(const std::string& ip, uint16_t port);
std::vector<char> read_file_chunked(const std::string& path, size_t offset, size_t len, bool& eof);
void write_file_append(const std::string& path, const std::vector<char>& data);
