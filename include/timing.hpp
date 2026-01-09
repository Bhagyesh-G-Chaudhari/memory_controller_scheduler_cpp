#pragma once
#include <cstdint>

struct Timing {
  uint32_t tRCD = 39;
  uint32_t tRAS = 76;
  uint32_t tRP  = 39;
  uint32_t tRC  = 115;

  uint32_t tRRD_L = 12;
  uint32_t tRRD_S = 8;

  uint32_t tCCD_L = 12;
  uint32_t tCCD_S = 8;

  uint32_t tBURST = 8;
  uint32_t tCL = 40;

  uint32_t tWR = 30;
  uint32_t tRTP = 18;
};

Timing default_timing();
