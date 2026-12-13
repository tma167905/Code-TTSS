cmake_minimum_required(VERSION 3.16)
project(ParallelLab LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(OpenMP REQUIRED)
add_executable(parallel_lab
  src/benchmark.cpp
  src/chunking.cpp
  src/computation.cpp
  src/configuration.cpp
  src/dataset.cpp
  src/early_stop.cpp
  src/main.cpp
  src/parallel.cpp
  src/scheduling.cpp
  src/sequential.cpp
)
target_include_directories(parallel_lab PRIVATE include)
target_link_libraries(parallel_lab PRIVATE OpenMP::OpenMP_CXX)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(parallel_lab PRIVATE -Wall -Wextra -Wpedantic)
endif()
enable_testing()
add_test(NAME grouped COMMAND parallel_lab --n 101 --group 16 --threads 2 --rounds 5 --repeats 2 --output grouped.csv)
add_test(NAME direct COMMAND parallel_lab --n 101 --direct --schedule guided --threads 2 --rounds 5 --repeats 2 --output direct.csv)
add_test(NAME empty COMMAND parallel_lab --n 0 --threads 2 --repeats 1 --output empty.csv)
add_test(NAME deadline_grouped COMMAND parallel_lab --n 100000 --rounds 1000 --threads 2 --stop-ms 1 --repeats 2 --output deadline_grouped.csv)
add_test(NAME deadline_direct COMMAND parallel_lab --n 100000 --rounds 1000 --threads 2 --direct --stop-ms 1 --repeats 2 --output deadline_direct.csv)
add_test(NAME deadline_empty COMMAND parallel_lab --n 0 --threads 2 --stop-ms 1 --repeats 1 --output deadline_empty.csv)
