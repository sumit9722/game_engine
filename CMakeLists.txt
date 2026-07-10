cmake_minimum_required(VERSION 3.20)
project(Engine_HFT VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror -O3 -march=native -flto -pthread")

include(FetchContent)
FetchContent_Declare(
  googlebenchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG v1.8.3
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Disable benchmark tests" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

add_executable(Renderer main.cpp)

add_executable(Engine_Benchmark benchmark.cpp)
target_link_libraries(Engine_Benchmark benchmark::benchmark)

file(COPY african_head.obj DESTINATION ${CMAKE_BINARY_DIR})
