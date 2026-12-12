// ============================================================================
//  dict_omp.cpp - BAN SONG SONG (OpenMP), doc cung du lieu nhu dict_seq.
//
//  Ho tro cac phuong an V1-V4 qua tham so dong lenh:
//    - lich (schedule): static | dynamic | guided        (V1, V2, V3)
//    - kich thuoc chunk                                   (V2)
//    - cach tong hop ket qua (agg): reduce | atomic       (V4)
//
//  Cach dung:
//    dict_omp <dictionary.txt> <target.txt> <threads> <schedule> <chunk> <agg>
//      threads : so luong luong     (vd 4, 8)
//      schedule: static|dynamic|guided
//      chunk   : kich thuoc chunk   (0 = mac dinh cua runtime)
//      agg     : reduce|atomic      (cach gop ket qua khop)
//
//  Vi du:
//    dict_omp data/dictionary.txt data/target.txt 8 dynamic 1000 reduce
//
//  In mot dong "RESULT,..." cung dinh dang voi dict_seq.
// ============================================================================
#include "common.hpp"
#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <omp.h>

// Thuat toan tim kiem song song (parallelSearch) va parseSchedule nam trong
// common.hpp (phan #ifdef _OPENMP) de dung chung voi benchmark.

int main(int argc, char** argv) {
    if (argc < 7) {
        std::cerr << "Dung: " << argv[0]
                  << " <dictionary.txt> <target.txt> <threads> <schedule> <chunk> <agg>\n";
        return 1;
    }
    std::string dictPath   = argv[1];
    std::string targetPath = argv[2];
    int         threads    = std::atoi(argv[3]);
    std::string schedule   = argv[4];
    int         chunk      = std::atoi(argv[5]);
    std::string agg        = argv[6];

    // Cau hinh runtime OpenMP: so luong + kieu lich + chunk.
    omp_set_num_threads(threads);
    omp_set_schedule(parseSchedule(schedule), chunk);   // chunk=0 -> mac dinh

    // (A) Doc tu dien -> T_io
    auto t0 = Clock::now();
    std::vector<std::string> dict = readDictionary(dictPath);
    auto t1 = Clock::now();
    double T_io = ms(t0, t1);

    // (B) Doc muc tieu -> T_init
    auto t2 = Clock::now();
    Target tg;
    if (!readTarget(targetPath, tg)) { std::cerr << "Loi doc target\n"; return 1; }
    auto t3 = Clock::now();
    double T_init = ms(t2, t3);

    // (C) Tim kiem song song -> T_compute
    long long matchCount = 0;
    auto t4 = Clock::now();
    long long idx = parallelSearch(dict, tg.salt, tg.digest, tg.N, agg, matchCount);
    auto t5 = Clock::now();
    double T_compute = ms(t4, t5);

    double T_total = T_io + T_init + T_compute;

    std::cerr << std::fixed << std::setprecision(3);
    std::cerr << "[omp] n=" << dict.size() << " N=" << tg.N
              << " threads=" << threads << " sched=" << schedule
              << " chunk=" << chunk << " agg=" << agg
              << " found=" << idx << " matches=" << matchCount
              << " | T_compute=" << T_compute << " ms\n";

    //  RESULT,version,n,N,threads,schedule,chunk,agg,T_io,T_init,T_compute,T_total,foundIndex,matchCount
    std::cout << "RESULT,omp," << dict.size() << "," << tg.N << ","
              << threads << "," << schedule << "," << chunk << "," << agg << ","
              << std::fixed << std::setprecision(4)
              << T_io << "," << T_init << "," << T_compute << "," << T_total
              << "," << idx << "," << matchCount << "\n";
    return 0;
}
