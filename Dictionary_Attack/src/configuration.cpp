#include "common.h"
#include <iostream>
#include <cstdlib>
#include <limits>
#include <stdexcept>
U number(const std::string& s) {
    if (s.empty() || s.find_first_not_of("0123456789") != std::string::npos) throw std::runtime_error("Expected unsigned integer: " + s);
    std::size_t pos = 0; U v = std::stoull(s, &pos); if (pos != s.size()) throw std::runtime_error("Invalid number"); return v;
}
static int positive_int(const std::string& s) { U v=number(s); if (!v || v>static_cast<U>(std::numeric_limits<int>::max())) throw std::runtime_error("Integer out of range"); return static_cast<int>(v); }
Config parse(int argc, char** argv) {
    Config c;
    for (int i=1;i<argc;++i) {
        std::string a=argv[i];
        if (a=="--help") {
            std::cout << "parallel_lab [--n N] [--rounds R] [--threads P] [--group K]\n"
                      << " [--schedule static|dynamic|guided] [--sched-chunk Q] [--direct]\n"
                      << " [--stop-ms MS] [--target V] [--repeats R] [--input numeric.txt] [--output file.csv]\n"; std::exit(0);
        }
        if (a=="--direct") { c.direct=true; continue; }
        if (++i>=argc) throw std::runtime_error("Missing value for " + a);
        std::string v=argv[i];
        if (a=="--n") c.n=number(v);
        else if (a=="--group") c.group=number(v);
        else if (a=="--stop-ms") c.stop_ms=positive_int(v);
        else if (a=="--target") { c.target=number(v); c.has_target=true; }
        else if (a=="--rounds") c.rounds=positive_int(v);
        else if (a=="--threads") c.threads=positive_int(v);
        else if (a=="--repeats") c.repeats=positive_int(v);
        else if (a=="--sched-chunk") c.sched_chunk=positive_int(v);
        else if (a=="--schedule") c.schedule=v;
        else if (a=="--output") c.output=v;
        else if (a=="--input") c.input=v;
        else throw std::runtime_error("Unknown option " + a);
    }
    if (!c.group || c.n>static_cast<U>(std::numeric_limits<std::int64_t>::max()) || c.group>static_cast<U>(std::numeric_limits<std::int64_t>::max())) throw std::runtime_error("Invalid size");
    if (c.schedule!="static" && c.schedule!="dynamic" && c.schedule!="guided") throw std::runtime_error("Invalid schedule");
    return c;
}

