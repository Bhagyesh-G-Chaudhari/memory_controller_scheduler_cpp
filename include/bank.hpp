#pragma once
#include <cstdint>
#include "types.hpp"

struct BankTimers {
  uint32_t tRCD=0;
  uint32_t tRAS=0;
  uint32_t tRP=0;
  uint32_t tRC=0;

  uint32_t tRRD_L=0;
  uint32_t tRRD_S=0;
  uint32_t tCCD_L=0;
  uint32_t tCCD_S=0;

  uint32_t tBURST=0;
  uint32_t tCL=0;
  uint32_t tWR=0;
  uint32_t tRTP=0;
};

struct Bank {
  BankPageState page=BankPageState::Closed;
  int32_t currentRow=-1;
  ReqState reqState=ReqState::NOT_PROCESSED;
  BankTimers tm{};
};
