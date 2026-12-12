// ============================================================================
//  dict_seq.cpp - BAN TUAN TU (V0), doc du lieu tu file do gen_data sinh ra.
//
//  Cach dung:
//    dict_seq <dictionary.txt> <target.txt> [earlyExit]
//      earlyExit: 1 = dung ngay khi tim thay, 0 = quet toan bo (mac dinh 0)
//
//  In mot dong "RESULT,..." de script benchmark doc duoc.
// ============================================================================
#include "common.hpp"
#include <iostream>
#include <iomanip>
#include <cstdlib>

// Thuat toan tim kiem tuan tu nam trong common.hpp (sequentialSearch)
// de dict_seq, dict_omp va benchmark dung chung dung mot logic.

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Dung: " << argv[0] << " <dictionary.txt> <target.txt> [earlyExit]\n";
        return 1;
    }
    std::string dictPath   = argv[1];
    std::string targetPath = argv[2];
    bool earlyExit = (argc > 3) ? (std::atoi(argv[3]) != 0) : false;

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

    // (C) Tim kiem tuan tu -> T_compute
    long long matchCount = 0;
    auto t4 = Clock::now();
    long long idx = sequentialSearch(dict, tg.salt, tg.digest, tg.N, earlyExit, matchCount);
    auto t5 = Clock::now();
    double T_compute = ms(t4, t5);

    double T_total = T_io + T_init + T_compute;

    // (D) In ket qua cho nguoi doc
    std::cerr << std::fixed << std::setprecision(3);
    std::cerr << "[seq] n=" << dict.size() << " N=" << tg.N
              << " found=" << idx << " matches=" << matchCount
              << " | T_io=" << T_io << " T_init=" << T_init
              << " T_compute=" << T_compute << " T_total=" << T_total << " ms\n";

    // (E) Dong may doc duoc (CSV). Thu tu cot khop voi dict_omp.
    //  RESULT,version,n,N,threads,schedule,chunk,agg,T_io,T_init,T_compute,T_total,foundIndex,matchCount
    std::cout << "RESULT,seq," << dict.size() << "," << tg.N
              << ",1,none,0,none,"
              << std::fixed << std::setprecision(4)
              << T_io << "," << T_init << "," << T_compute << "," << T_total
              << "," << idx << "," << matchCount << "\n";
    return 0;
}
