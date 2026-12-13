#include "common.h"
#include <fstream>
#include <numeric>
#include <stdexcept>
std::vector<U> dataset(const Config& c) {
    std::vector<U> a;
    if (c.input.empty()) { a.resize(c.n); std::iota(a.begin(),a.end(),U{1}); }
    else { std::ifstream in(c.input); if (!in) throw std::runtime_error("Cannot open input"); std::string s; while(in>>s) a.push_back(number(s)); if(in.bad()) throw std::runtime_error("Input read error"); }
    return a;
}

