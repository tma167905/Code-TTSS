#include "common.h"
#include <iostream>
#include <exception>
int main(int argc,char** argv) {
    try { return benchmark(parse(argc,argv)); }
    catch(const std::exception& e) { std::cerr<<"Error: "<<e.what()<<'\n'; return 1; }
}

#include <stdexcept>
Result run(const Config& c, bool parallel_mode) {
    Result r; auto total=Clock::now(), t=total;
    auto d=dataset(c); r.io=elapsed(t); t=Clock::now();
    std::vector<Range> b;
    if (parallel_mode) { configure(c); if (!c.direct) b=chunking(d.size(),c.group); }
    r.init=elapsed(t); t=Clock::now();
    EarlyStop stop(c.stop_ms,t);
    auto work = parallel_mode ? parallel(c,d,b,stop) : sequential(d,c.rounds,stop,c.target,c.has_target);
    auto sum=work.sum, count=work.count; int actual=work.actual;
    r.compute=elapsed(t); t=Clock::now();
    r.checksum=sum; r.count=count; r.actual=actual; r.n=d.size(); r.stopped=count<d.size();
    r.match=stop.match_index();
    if (count>d.size() || (!c.early() && count!=d.size()) || (r.stopped && !stop.signaled())) throw std::runtime_error("Processed count mismatch");
    r.final=elapsed(t); r.total=elapsed(total); return r;
}

