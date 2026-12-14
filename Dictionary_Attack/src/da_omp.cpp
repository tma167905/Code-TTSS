#include "common.h"
#include <omp.h>
WorkResult parallel(const Config& c, const std::vector<U>& d, const std::vector<Range>& b, EarlyStop& stop) {
    U sum=0,count=0; int actual=1; const int rounds=c.rounds;
    const U target=c.target; const bool has_target=c.has_target;
    // Hai che do co chu dich de SO SANH:
    //  - direct:  lap thang tren N phan tu, de OpenMP tu chia (schedule runtime).
    //  - grouped: chia truoc thanh cac nhom (chunking) roi lap tren nhom - minh hoa
    //             tuong minh khai niem "to chuc nhom tac vu". Viec dung schedule(runtime)
    //             len cac nhom la co y de do anh huong cua chinh sach lap lich tren
    //             don vi la "nhom", khong phai de thay the co che chunk san cua OpenMP.
    if (c.direct) {
        const auto n=static_cast<std::int64_t>(d.size());
        #pragma omp parallel num_threads(c.threads) default(none) shared(d,n,rounds,actual,stop,target,has_target) reduction(+:sum,count)
        {
            #pragma omp single
            actual=omp_get_num_threads();
            #pragma omp for schedule(runtime)
            for (std::int64_t i=0;i<n;++i) {
                if (stop.should_stop(static_cast<U>(i))) continue;
                U v=compute(d[i],rounds); sum+=v; ++count;
                if (has_target && v==target) stop.found(static_cast<U>(i));  // dung khi tim thay khop
            }
        }
    } else {
        const auto m=static_cast<std::int64_t>(b.size());
        #pragma omp parallel num_threads(c.threads) default(none) shared(d,b,m,rounds,actual,stop,target,has_target) reduction(+:sum,count)
        {
            #pragma omp single
            actual=omp_get_num_threads();
            #pragma omp for schedule(runtime)
            for (std::int64_t j=0;j<m;++j) {
                for (auto i=b[j].begin;i<b[j].end;++i) {
                    if (stop.should_stop(i)) break;
                    U v=compute(d[i],rounds); sum+=v; ++count;
                    if (has_target && v==target) stop.found(i);  // dung khi tim thay khop
                }
            }
        }
    }
    return {sum,count,actual};
}
