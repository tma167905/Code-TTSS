#include "common.h"
WorkResult sequential(const std::vector<U>& d, int rounds, EarlyStop& stop) {
    U sum=0,count=0;
    for (U x:d) { if (stop.should_stop()) break; sum+=compute(x,rounds); ++count; }
    return {sum,count,1};
}
