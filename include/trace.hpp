#pragma once
#include <string>
#include <vector>
#include "types.hpp"

DecodedAddr decode_addr(uint64_t addr);
std::vector<Request> load_trace(const std::string& path);
