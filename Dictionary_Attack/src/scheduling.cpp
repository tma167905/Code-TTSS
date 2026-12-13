#include "common.h"
#include <omp.h>
void configure(const Config& c) {
    omp_set_dynamic(0);
    omp_sched_t s=c.schedule=="static"?omp_sched_static:c.schedule=="dynamic"?omp_sched_dynamic:omp_sched_guided;
    omp_set_schedule(s,c.sched_chunk);
}

