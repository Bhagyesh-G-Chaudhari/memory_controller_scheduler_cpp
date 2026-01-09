#pragma once
#include <deque>
#include <fstream>
#include <string>
#include <vector>
#include "types.hpp"
#include "bank.hpp"
#include "timing.hpp"

enum class Policy { ClosedPage, OpenPage };

struct Config {
  Policy policy = Policy::ClosedPage;
  uint32_t max_queue = 16;
  uint32_t max_bg = 8;   // 0..7
  uint32_t max_bank = 4; // 0..3
  uint64_t max_cpu_ticks = 0; // 0 = run until done
};

class SchedulerSim {
public:
  SchedulerSim(Config cfg, Timing t);

  void load(const std::vector<Request>& trace);
  void run(const std::string& out_path);

private:
  Config cfg_;
  Timing t_;
  std::vector<Request> trace_;
  size_t trace_idx_ = 0;

  std::deque<Request> q_;
  std::vector<std::vector<Bank>> banks_; // [bg][bank]

  uint64_t cpu_tick_ = 0;
  uint64_t dimm_tick_ = 0;

  void init_banks();
  void enqueue_arrivals();
  void update_timers_on_dimm_tick();
  void process_head_request(std::ofstream& out);

  void closed_policy(std::ofstream& out);
  void open_policy(std::ofstream& out);

  void issue_cmd(std::ofstream& out, const char* cmd, int bg, int bank, uint32_t rowcol);

  bool bank_idle(int bg,int bank) const;
  bool can_issue_act(int bg) const;
  bool can_issue_rdwr(int bg,int bank) const;
  bool can_issue_pre(int bg,int bank, Op op) const;
};
