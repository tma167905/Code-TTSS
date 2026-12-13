#pragma once

// types
#include <cstdint>
#include <cstddef>
#include <vector>
using U = std::uint64_t;
struct Range { std::size_t begin, end; };
struct Result { U checksum=0, count=0, n=0; bool stopped=false; int actual=1; double io=0, init=0, compute=0, final=0, total=0; };
struct WorkResult { U sum=0, count=0; int actual=1; };

// timing
#include <chrono>
using Clock = std::chrono::steady_clock;
inline double elapsed(Clock::time_point t) { return std::chrono::duration<double>(Clock::now()-t).count(); }

// configuration
#include <string>
struct Config {
    std::size_t n = 1000000, group = 1024;
    int rounds = 100, threads = 4, repeats = 5, sched_chunk = 1;
    std::string schedule = "static", output = "results.csv", input;
    bool direct = false;
    int stop_ms = 0;
};
U number(const std::string& s);
Config parse(int argc, char** argv);

// early_stop
#include <atomic>
class EarlyStop {
    bool limited_;
    Clock::time_point deadline_;
    std::atomic<bool> stop_{false};
public:
    EarlyStop(int ms, Clock::time_point start);
    bool should_stop();
    bool signaled() const;
};

// computation
U compute(U x, int rounds);

// chunking
std::vector<Range> chunking(std::size_t n, std::size_t k);

// dataset
std::vector<U> dataset(const Config& c);

// scheduling
void configure(const Config& c);

// sequential
WorkResult sequential(const std::vector<U>& d, int rounds, EarlyStop& stop);

// parallel
WorkResult parallel(const Config& c, const std::vector<U>& d, const std::vector<Range>& b, EarlyStop& stop);

// execution
Result run(const Config& c, bool is_parallel);

// statistics
#include <vector>
double quantile(std::vector<double> v,double q);

// output
#include <ostream>
void csv(std::ostream& o,const Config& c,const Result& r,int rep,bool par);

// benchmark
int benchmark(const Config& c);
