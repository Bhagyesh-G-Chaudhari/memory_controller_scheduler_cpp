#include "trace.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

DecodedAddr decode_addr(uint64_t addr){
  DecodedAddr d;
  d.row = (uint32_t)((addr >> 18) & 0xFFFFu); // [33:18]
  uint32_t col_hi = (uint32_t)((addr >> 12) & 0x3Fu); // [17:12]
  uint32_t col_lo = (uint32_t)((addr >> 2)  & 0xFu);  // [5:2]
  d.col = (col_hi << 4) | col_lo;
  d.bank = (uint32_t)((addr >> 10) & 0x3u); // [11:10]
  d.bankGroup = (uint32_t)((addr >> 7) & 0x7u); // [9:7]
  return d;
}

static uint64_t parse_hex_like(const std::string& s){
  uint64_t v = 0;
  std::stringstream ss;
  ss << std::hex << s;
  ss >> v;
  return v;
}

std::vector<Request> load_trace(const std::string& path){
  std::ifstream in(path);
  if(!in) throw std::runtime_error("Failed to open trace: " + path);
  std::vector<Request> out;
  std::string line;
  while(std::getline(in,line)){
    if(line.empty() || line[0]=='#') continue;
    std::istringstream iss(line);
    Request r;
    std::string addr_s;
    int op_i = 0;
    if(!(iss >> r.time_cpu >> r.core >> op_i >> addr_s)) continue;
    r.op = (op_i==1) ? Op::Write : Op::Read;
    r.addr = parse_hex_like(addr_s);
    r.da = decode_addr(r.addr);
    out.push_back(r);
  }
  return out;
}
