#include "common.h"
WorkResult sequential(const std::vector<U>& d, int rounds, EarlyStop& stop, U target, bool has_target) {
    U sum=0,count=0;
    for (U i=0;i<d.size();++i) {
        if (stop.should_stop(i)) break;
        U v=compute(d[i],rounds);
        sum+=v; ++count;
        if (has_target && v==target) { stop.found(i); break; }  // dung khi tim thay khop
    }
    return {sum,count,1};
}
