#include "common.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
int benchmark(const Config& c) {
        std::ofstream out(c.output); if(!out) throw std::runtime_error("Cannot open output");
        out << "mode,n,rounds,requested_threads,actual_threads,schedule,group_size,sched_chunk,repeat,checksum,io_s,init_s,compute_s,final_s,total_s,processed_count,stopped_early,stop_ms,items_per_s\n" << std::setprecision(17);
        std::vector<double> seq,par,st,pt,sc,pc; int actual=1; U match=NO_MATCH;
        // Untimed warmup, also checks correctness.
        auto w1=run(c,false),w2=run(c,true); if(!c.early() && (w1.checksum!=w2.checksum || w1.count!=w2.count)) throw std::runtime_error("Warmup validation failed");
        for(int i=1;i<=c.repeats;++i) {
            Result a,b;
            if(i%2) { a=run(c,false); b=run(c,true); } else { b=run(c,true); a=run(c,false); }
            if(!c.early() && (a.checksum!=b.checksum || a.count!=b.count || a.checksum!=w1.checksum || a.count!=w1.count)) throw std::runtime_error("Validation failed or input changed");
            if(i>1 && actual!=b.actual) throw std::runtime_error("Thread team changed between repeats");
            actual=b.actual; if(b.match!=NO_MATCH) match=b.match; csv(out,c,a,i,false); csv(out,c,b,i,true);
            sc.push_back(a.count); pc.push_back(b.count); seq.push_back(a.compute); par.push_back(b.compute); st.push_back(a.total); pt.push_back(b.total);
        }
        if(!out) throw std::runtime_error("CSV write failed");
        const double s=quantile(seq,.5),p=quantile(par,.5),ts=quantile(st,.5),tp=quantile(pt,.5);
        if(c.early()) {
            const char* mode = c.has_target ? (c.stop_ms ? "Target+deadline mode" : "Target mode") : "Deadline mode";
            std::cout<<mode<<": count invariants PASS\nSequential median processed: "<<quantile(sc,.5)<<"\nParallel median processed: "<<quantile(pc,.5)<<'\n';
            if(c.has_target) { if(match==NO_MATCH) std::cout<<"Target not found in dataset.\n"; else std::cout<<"Match found at index: "<<match<<'\n'; }
            std::cout<<"Different work amounts: speedup and checksum equality not evaluated.\nCSV: "<<c.output<<'\n';
            return 0;
        }
        std::cout<<std::setprecision(8)<<"Validation: PASS\nActual threads: "<<actual<<"\nCompute median sequential (s): "<<s<<"\nCompute median parallel (s): "<<p<<"\nCompute IQR sequential (s): "<<quantile(seq,.75)-quantile(seq,.25)<<"\nCompute IQR parallel (s): "<<quantile(par,.75)-quantile(par,.25)<<"\nCompute speedup: "<<(p>0?s/p:0)<<"\nCompute efficiency (%): "<<(p>0?100*s/p/actual:0)<<"\nTotal speedup: "<<(tp>0?ts/tp:0)<<"\nCSV: "<<c.output<<'\n';
    return 0;
}

#include <algorithm>
double quantile(std::vector<double> v,double q) { std::sort(v.begin(),v.end()); double p=q*(v.size()-1); auto i=static_cast<std::size_t>(p); auto j=std::min(i+1,v.size()-1); return v[i]+(p-i)*(v[j]-v[i]); }


void csv(std::ostream& o,const Config& c,const Result& r,int rep,bool par) {
    o << (par?(c.direct?"direct":"grouped"):"sequential") << ',' << r.n << ',' << c.rounds << ',' << (par?c.threads:1) << ',' << r.actual << ',' << (par?c.schedule:"none") << ',' << (par&&!c.direct?c.group:0) << ',' << (par?c.sched_chunk:0) << ',' << rep << ',' << r.checksum << ',' << r.io << ',' << r.init << ',' << r.compute << ',' << r.final << ',' << r.total << ',' << r.count << ',' << r.stopped << ',' << c.stop_ms << ',' << (r.compute>0?r.count/r.compute:0) << '\n';
}

