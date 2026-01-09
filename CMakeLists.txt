cmake_minimum_required(VERSION 3.16)
project(memory_controller_scheduler_cpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(mc_sched
  src/main.cpp
  src/trace.cpp
  src/timing.cpp
  src/scheduler.cpp
)

target_include_directories(mc_sched PRIVATE include)
