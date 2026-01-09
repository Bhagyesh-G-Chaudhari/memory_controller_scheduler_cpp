#pragma once
#include <cstdint>
#include <string>

enum class Op : uint8_t { Read=0, Write=1 };

enum class BankPageState : uint8_t { Closed=0, Open=1 };

enum class ReqState : uint8_t {
  NOT_PROCESSED=0,
  ACT0,
  ACT1,
  RD0,
  RD1,
  WR0,
  WR1,
  PRE,
  PROCESSED,
  PAGE_HIT,
  PAGE_MISS
};

inline const char* to_string(ReqState s){
  switch(s){
    case ReqState::NOT_PROCESSED: return "NOT_PROCESSED";
    case ReqState::ACT0: return "ACT0";
    case ReqState::ACT1: return "ACT1";
    case ReqState::RD0: return "RD0";
    case ReqState::RD1: return "RD1";
    case ReqState::WR0: return "WR0";
    case ReqState::WR1: return "WR1";
    case ReqState::PRE: return "PRE";
    case ReqState::PROCESSED: return "PROCESSED";
    case ReqState::PAGE_HIT: return "PAGE_HIT";
    case ReqState::PAGE_MISS: return "PAGE_MISS";
    default: return "UNKNOWN";
  }
}

struct DecodedAddr {
  uint32_t bankGroup=0; // 0..7
  uint32_t bank=0;      // 0..3
  uint32_t row=0;
  uint32_t col=0;
};

struct Request {
  uint64_t time_cpu=0;
  uint32_t core=0;
  Op op=Op::Read;
  uint64_t addr=0;

  DecodedAddr da{};
  ReqState state=ReqState::NOT_PROCESSED;
  ReqState next=ReqState::NOT_PROCESSED;
};
