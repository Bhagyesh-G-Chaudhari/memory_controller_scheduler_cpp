# Memory Controller Scheduler Simulator (C++)

## Features
- Trace-driven simulation (arrival time in CPU ticks)
- Two policies:
  - `--policy closed` (Closed-page, LEVEL_0-like)
  - `--policy open`   (Open-page, LEVEL_1-like with page-hit optimization)
- BankGroup/Bank state machine with DDR-style timing constraints
- Command log similar to SV `IssueCommand()` (ACT/RD/WR/PRE)

## Build
```bash
cmake -S . -B build
cmake --build build -j
```

## Run
```bash
./build/mc_sched --trace data/trace.txt --policy closed --out dram_cpp.txt
./build/mc_sched --trace data/trace.txt --policy open   --out dram_cpp.txt
```

## Trace format (matches SV project)
Each line:
```
<time_cpu_ticks> <core> <op> <addr_hex>
```
Where `op` is:
- `0` = DATA_READ
- `1` = DATA_WRITE

Address decode matches the SV project:
- row  = addr[33:18]
- bank = addr[11:10]
- bankGroup = addr[9:7]
- col  = {addr[17:12], addr[5:2]}  (used for logging)
