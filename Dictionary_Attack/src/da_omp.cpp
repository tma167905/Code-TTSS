#include "common.h"
#include <omp.h>
WorkResult parallel(const Config& c, const std::vector<U>& d, const std::vector<Range>& b, EarlyStop& stop) {
    U sum=0,count=0; int actual=1; const int rounds=c.rounds;
    if (c.direct) {
        const auto n=static_cast<std::int64_t>(d.size());
        #pragma omp parallel num_threads(c.threads) default(none) shared(d,n,rounds,actual,stop) reduction(+:sum,count)
        {
            #pragma omp single
            actual=omp_get_num_threads();
            #pragma omp for schedule(runtime)
            for (std::int64_t i=0;i<n;++i) { if (stop.should_stop()) continue; sum+=compute(d[i],rounds); ++count; }
        }
    } else {
        const auto m=static_cast<std::int64_t>(b.size());
        #pragma omp parallel num_threads(c.threads) default(none) shared(d,b,m,rounds,actual,stop) reduction(+:sum,count)
        {
            #pragma omp single
            actual=omp_get_num_threads();
            #pragma omp for schedule(runtime)
            for (std::int64_t j=0;j<m;++j) {
                for (auto i=b[j].begin;i<b[j].end;++i) { if (stop.should_stop()) break; sum+=compute(d[i],rounds); ++count; }
            }
        }
    }
    return {sum,count,actual};
}
