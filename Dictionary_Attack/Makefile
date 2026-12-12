# Makefile cho du an Dictionary Attack song song (Linux/macOS, g++).
# Windows + Visual Studio 2022: xem README.md.

CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -funroll-loops -std=c++17 -Wall
OMPFLAGS ?= -fopenmp

all: gen_data dict_seq dict_omp benchmark

gen_data: gen_data.cpp common.hpp
	$(CXX) $(CXXFLAGS) gen_data.cpp -o gen_data

dict_seq: dict_seq.cpp common.hpp
	$(CXX) $(CXXFLAGS) dict_seq.cpp -o dict_seq

dict_omp: dict_omp.cpp common.hpp
	$(CXX) $(CXXFLAGS) $(OMPFLAGS) dict_omp.cpp -o dict_omp

benchmark: benchmark.cpp common.hpp
	$(CXX) $(CXXFLAGS) $(OMPFLAGS) benchmark.cpp -o benchmark

clean:
	rm -f gen_data dict_seq dict_omp benchmark
	rm -rf data result

.PHONY: all clean
