#include "scheduler.hpp"
#include <algorithm>
#include <stdexcept>

SchedulerSim::SchedulerSim(Config cfg, Timing t): cfg_(cfg), t_(t) {
  init_banks();
}

void SchedulerSim::init_banks(){
  banks_.assign(cfg_.max_bg, std::vector<Bank>(cfg_.max_bank));
  for(uint32_t bg=0; bg<cfg_.max_bg; ++bg){
    for(uint32_t b=0; b<cfg_.max_bank; ++b){
      banks_[bg][b] = Bank{};
    }
  }
}

void SchedulerSim::load(const std::vector<Request>& trace){
  trace_ = trace;
  trace_idx_ = 0;
  q_.clear();
  cpu_tick_ = 0;
  dimm_tick_ = 0;
  init_banks();
}

static void inc_cap(uint32_t& v, uint32_t cap){ if(v < cap) v++; }

void SchedulerSim::update_timers_on_dimm_tick(){
  for(uint32_t bg=0; bg<cfg_.max_bg; ++bg){
    for(uint32_t b=0; b<cfg_.max_bank; ++b){
      Bank& bk = banks_[bg][b];
      auto& tm = bk.tm;

      // BG spacing timers (simplified)
      inc_cap(tm.tRRD_L, t_.tRRD_L);
      inc_cap(tm.tRRD_S, t_.tRRD_S);

      switch(bk.reqState){
        case ReqState::ACT0:
        case ReqState::ACT1:
          inc_cap(tm.tRCD, t_.tRCD);
          inc_cap(tm.tRAS, t_.tRAS);
          inc_cap(tm.tRC,  t_.tRC);
          break;

        case ReqState::RD0:
        case ReqState::RD1:
          inc_cap(tm.tCL, t_.tCL);
          if(tm.tCL >= t_.tCL) inc_cap(tm.tBURST, t_.tBURST);
          inc_cap(tm.tRAS, t_.tRAS);
          inc_cap(tm.tRTP, t_.tRTP);
          break;

        case ReqState::WR0:
        case ReqState::WR1:
          inc_cap(tm.tWR, t_.tWR);
          inc_cap(tm.tRAS, t_.tRAS);
          break;

        case ReqState::PRE:
          inc_cap(tm.tRP, t_.tRP);
          break;

        default:
          break;
      }

      // Column-to-column spacing
      inc_cap(tm.tCCD_L, t_.tCCD_L);
      inc_cap(tm.tCCD_S, t_.tCCD_S);
    }
  }
}

void SchedulerSim::enqueue_arrivals(){
  while(trace_idx_ < trace_.size() && trace_[trace_idx_].time_cpu == cpu_tick_){
    if(q_.size() < cfg_.max_queue) q_.push_back(trace_[trace_idx_]);
    trace_idx_++;
  }
}

bool SchedulerSim::bank_idle(int bg,int bank) const {
  return banks_[bg][bank].reqState == ReqState::NOT_PROCESSED;
}

bool SchedulerSim::can_issue_act(int bg) const {
  // Require BG-wide tRRD satisfied (approx)
  for(uint32_t b=0; b<cfg_.max_bank; ++b){
    const auto& tm = banks_[bg][b].tm;
    if(tm.tRRD_L < t_.tRRD_L || tm.tRRD_S < t_.tRRD_S) return false;
  }
  return true;
}

bool SchedulerSim::can_issue_rdwr(int bg,int bank) const {
  const auto& tm = banks_[bg][bank].tm;
  if(tm.tRCD < t_.tRCD) return false;
  if(tm.tCCD_L < t_.tCCD_L || tm.tCCD_S < t_.tCCD_S) return false;
  return true;
}

bool SchedulerSim::can_issue_pre(int bg,int bank, Op op) const {
  const auto& tm = banks_[bg][bank].tm;
  if(tm.tRAS < t_.tRAS) return false;
  if(op == Op::Read){
    if(tm.tRTP < t_.tRTP) return false;
  } else {
    if(tm.tWR < t_.tWR) return false;
  }
  return true;
}

void SchedulerSim::issue_cmd(std::ofstream& out, const char* cmd, int bg, int bank, uint32_t rowcol){
  out << cpu_tick_ << " " << 0 << " " << cmd << " " << bg << " " << bank << " " << rowcol << "\n";
}

void SchedulerSim::closed_policy(std::ofstream& out){
  if(q_.empty()) return;
  Request& r = q_.front();
  int bg = (int)r.da.bankGroup;
  int b  = (int)r.da.bank;
  Bank& bk = banks_[bg][b];

  if(r.state == ReqState::NOT_PROCESSED){
    if(bank_idle(bg,b) && can_issue_act(bg)){
      issue_cmd(out, "ACT", bg, b, r.da.row);
      bk.page = BankPageState::Open;
      bk.currentRow = (int32_t)r.da.row;
      bk.reqState = ReqState::ACT0;
      bk.tm.tRCD = bk.tm.tRAS = bk.tm.tRC = 0;
      for(uint32_t bi=0; bi<cfg_.max_bank; ++bi){
        banks_[bg][bi].tm.tRRD_L = 0;
        banks_[bg][bi].tm.tRRD_S = 0;
      }
      r.state = ReqState::ACT0;
    }
    return;
  }

  if(r.state == ReqState::ACT0 || r.state == ReqState::ACT1){
    if(can_issue_rdwr(bg,b)){
      if(r.op == Op::Read){
        issue_cmd(out, "RD", bg, b, r.da.col);
        bk.reqState = ReqState::RD0;
        r.state = ReqState::RD0;
        bk.tm.tCL = 0; bk.tm.tBURST = 0; bk.tm.tRTP = 0;
      } else {
        issue_cmd(out, "WR", bg, b, r.da.col);
        bk.reqState = ReqState::WR0;
        r.state = ReqState::WR0;
        bk.tm.tWR = 0;
      }
      bk.tm.tCCD_L = 0; bk.tm.tCCD_S = 0;
    }
    return;
  }

  if(r.state == ReqState::RD0){
    if(bk.tm.tCL >= t_.tCL && bk.tm.tBURST >= t_.tBURST && can_issue_pre(bg,b, Op::Read)){
      issue_cmd(out, "PRE", bg, b, (uint32_t)bk.currentRow);
      bk.reqState = ReqState::PRE;
      r.state = ReqState::PRE;
      bk.tm.tRP = 0;
    }
    return;
  }

  if(r.state == ReqState::WR0){
    if(bk.tm.tWR >= t_.tWR && can_issue_pre(bg,b, Op::Write)){
      issue_cmd(out, "PRE", bg, b, (uint32_t)bk.currentRow);
      bk.reqState = ReqState::PRE;
      r.state = ReqState::PRE;
      bk.tm.tRP = 0;
    }
    return;
  }

  if(r.state == ReqState::PRE){
    if(bk.tm.tRP >= t_.tRP){
      bk.page = BankPageState::Closed;
      bk.currentRow = -1;
      bk.reqState = ReqState::NOT_PROCESSED;
      q_.pop_front();
    }
    return;
  }
}

void SchedulerSim::open_policy(std::ofstream& out){
  if(q_.empty()) return;
  Request& r = q_.front();
  int bg = (int)r.da.bankGroup;
  int b  = (int)r.da.bank;
  Bank& bk = banks_[bg][b];

  if(r.state == ReqState::NOT_PROCESSED){
    if(bk.page == BankPageState::Open && bk.currentRow == (int32_t)r.da.row){
      r.state = ReqState::PAGE_HIT;
      bk.reqState = ReqState::PAGE_HIT;
    } else if(bk.page == BankPageState::Open && bk.currentRow != (int32_t)r.da.row){
      r.state = ReqState::PAGE_MISS;
      bk.reqState = ReqState::PAGE_MISS;
    } else {
      r.state = ReqState::ACT0;
      bk.reqState = ReqState::ACT0;
    }
  }

  if(r.state == ReqState::PAGE_HIT){
    if(can_issue_rdwr(bg,b)){
      if(r.op == Op::Read){
        issue_cmd(out, "RD", bg, b, r.da.col);
        bk.tm.tCL = 0; bk.tm.tBURST = 0; bk.tm.tRTP = 0;
      } else {
        issue_cmd(out, "WR", bg, b, r.da.col);
        bk.tm.tWR = 0;
      }
      bk.tm.tCCD_L = 0; bk.tm.tCCD_S = 0;
      // complete after respective timers, no PRE
      r.state = (r.op == Op::Read) ? ReqState::RD0 : ReqState::WR0;
      bk.reqState = r.state;
    }
    return;
  }

  if(r.state == ReqState::PAGE_MISS){
    // PRE old row then ACT new
    if(can_issue_pre(bg,b, Op::Read)){ // conservative gate
      issue_cmd(out, "PRE", bg, b, (uint32_t)bk.currentRow);
      bk.tm.tRP = 0;
      r.state = ReqState::PRE;
      bk.reqState = ReqState::PRE;
    }
    return;
  }

  if(r.state == ReqState::PRE){
    if(bk.tm.tRP >= t_.tRP){
      bk.page = BankPageState::Closed;
      bk.currentRow = -1;
      bk.reqState = ReqState::NOT_PROCESSED;
      r.state = ReqState::ACT0;
    }
    return;
  }

  if(r.state == ReqState::ACT0 || r.state == ReqState::ACT1){
    if(bk.page != BankPageState::Open && can_issue_act(bg)){
      issue_cmd(out, "ACT", bg, b, r.da.row);
      bk.page = BankPageState::Open;
      bk.currentRow = (int32_t)r.da.row;
      bk.reqState = ReqState::ACT1;
      r.state = ReqState::ACT1;
      bk.tm.tRCD = bk.tm.tRAS = bk.tm.tRC = 0;
      for(uint32_t bi=0; bi<cfg_.max_bank; ++bi){
        banks_[bg][bi].tm.tRRD_L = 0;
        banks_[bg][bi].tm.tRRD_S = 0;
      }
    }
    if(bk.page == BankPageState::Open && bk.currentRow == (int32_t)r.da.row && can_issue_rdwr(bg,b)){
      if(r.op == Op::Read){
        issue_cmd(out, "RD", bg, b, r.da.col);
        bk.tm.tCL = 0; bk.tm.tBURST = 0; bk.tm.tRTP = 0;
      } else {
        issue_cmd(out, "WR", bg, b, r.da.col);
        bk.tm.tWR = 0;
      }
      bk.tm.tCCD_L = 0; bk.tm.tCCD_S = 0;
      r.state = (r.op == Op::Read) ? ReqState::RD0 : ReqState::WR0;
      bk.reqState = r.state;
    }
    return;
  }

  if(r.state == ReqState::RD0){
    if(bk.tm.tCL >= t_.tCL && bk.tm.tBURST >= t_.tBURST){
      bk.reqState = ReqState::NOT_PROCESSED;
      q_.pop_front();
    }
    return;
  }

  if(r.state == ReqState::WR0){
    if(bk.tm.tWR >= t_.tWR){
      bk.reqState = ReqState::NOT_PROCESSED;
      q_.pop_front();
    }
    return;
  }
}

void SchedulerSim::process_head_request(std::ofstream& out){
  if(cfg_.policy == Policy::ClosedPage) closed_policy(out);
  else open_policy(out);
}

void SchedulerSim::run(const std::string& out_path){
  std::ofstream out(out_path);
  if(!out) throw std::runtime_error("Failed to open output: " + out_path);

  auto done = [&](){
    return (trace_idx_ >= trace_.size()) && q_.empty();
  };

  while(true){
    if(cfg_.max_cpu_ticks && cpu_tick_ >= cfg_.max_cpu_ticks) break;

    enqueue_arrivals();

    // DIMM tick every 2 CPU ticks (matches SV clock ratio)
    if((cpu_tick_ % 2) == 0){
      dimm_tick_++;
      update_timers_on_dimm_tick();
    }

    process_head_request(out);

    if(done()) break;
    cpu_tick_++;
  }
}
