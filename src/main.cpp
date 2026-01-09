#include "scheduler.hpp"
#include "trace.hpp"
#include "timing.hpp"
#include <iostream>
#include <string>

static Policy parse_policy(const std::string& s){
  if(s == "closed") return Policy::ClosedPage;
  if(s == "open") return Policy::OpenPage;
  return Policy::ClosedPage;
}

int main(int argc, char** argv){
  std::string trace_path = "data/trace.txt";
  std::string out_path = "dram_cpp.txt";
  std::string pol = "closed";
  uint64_t max_ticks = 0;

  for(int i=1;i<argc;i++){
    std::string a = argv[i];
    if(a=="--trace" && i+1<argc) trace_path = argv[++i];
    else if(a=="--out" && i+1<argc) out_path = argv[++i];
    else if(a=="--policy" && i+1<argc) pol = argv[++i];
    else if(a=="--max" && i+1<argc) max_ticks = std::stoull(argv[++i]);
    else if(a=="--help"){
      std::cout << "Usage: mc_sched --trace <trace.txt> --policy closed|open --out <dram.txt> [--max <cpu_ticks>]\n";
      return 0;
    }
  }

  auto trace = load_trace(trace_path);

  Config cfg;
  cfg.policy = parse_policy(pol);
  cfg.max_cpu_ticks = max_ticks;

  SchedulerSim sim(cfg, default_timing());
  sim.load(trace);
  sim.run(out_path);

  std::cout << "Done. Wrote " << out_path << "\n";
  return 0;
}
