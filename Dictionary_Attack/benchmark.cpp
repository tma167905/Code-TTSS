#include "common.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <omp.h>

// ------------------------- CAU HINH THU NGHIEM ------------------------------
static const int                      N_ROUNDS = 500;       // so vong key-stretching
static const std::string              MODE     = "miss";    // miss = quet toan bo
static const std::vector<size_t>      SIZES    = {100000, 500000, 2000000};
static const std::vector<int>         THREADS  = {1, 2, 4, 8};
static const std::vector<std::pair<std::string,int>> SCHEDULES = {
    {"static", 0}, {"dynamic", 1000}, {"guided", 0}
};
static const std::string              AGG      = "reduce";  // reduce | atomic
static const int                      REPS     = 5;         // >= 5
static const unsigned                 SEED     = 12345;
static const std::string              DATA_DIR   = "data";
static const std::string              RESULT_DIR = "result";
// ----------------------------------------------------------------------------

struct Stat { double median, vmin, vmax, iqr, stdev; };

// Phan vi theo noi suy tuyen tinh (giong numpy / statistics.quantiles inclusive).
static double percentile(std::vector<double> v, double p) {
    std::sort(v.begin(), v.end());
    if (v.size() == 1) return v[0];
    double pos = p * (v.size() - 1);
    size_t lo = (size_t)pos;
    double frac = pos - lo;
    if (lo + 1 < v.size()) return v[lo] + frac * (v[lo+1] - v[lo]);
    return v[lo];
}

static Stat dispersion(const std::vector<double>& v) {
    Stat s;
    s.median = percentile(v, 0.5);
    s.vmin = *std::min_element(v.begin(), v.end());
    s.vmax = *std::max_element(v.begin(), v.end());
    s.iqr = percentile(v, 0.75) - percentile(v, 0.25);
    double mean = 0; for (double x : v) mean += x; mean /= v.size();
    double acc = 0; for (double x : v) acc += (x-mean)*(x-mean);
    s.stdev = (v.size() >= 2) ? std::sqrt(acc / (v.size()-1)) : 0.0;
    return s;
}

// Ghi log vua ra man hinh vua vao bo dem (de luu summary.txt).
struct Logger {
    std::ostringstream buf;
    template <class T> Logger& operator<<(const T& x) {
        std::cout << x; buf << x; return *this;
    }
    // ho tro std::endl va cac manipulator
    Logger& operator<<(std::ostream& (*f)(std::ostream&)) {
        std::cout << f; buf << f; return *this;
    }
};

int main() {
    std::filesystem::create_directories(DATA_DIR);
    std::filesystem::create_directories(RESULT_DIR);

    Logger log;
    std::ostringstream csv;
    csv << "n,N,version,threads,schedule,chunk,median_ms,min_ms,max_ms,"
           "iqr_ms,stdev_ms,speedup,efficiency\n";

    const std::string salt = "s@lt_demo_2026";

    for (size_t n : SIZES) {
        log << "\n================ n = " << n << " , N = " << N_ROUNDS
            << " , mode = " << MODE << " ================\n";

        // 1) Sinh tu dien trong bo nho + luu ra data/ de kiem tra.
        std::vector<std::string> dict = generateDictionary(n, SEED);
        Target tg; tg.salt = salt; tg.N = N_ROUNDS; tg.mode = MODE;
        std::string targetPw;
        if (MODE == "miss") { targetPw = "__khong_co_trong_tu_dien__"; tg.targetIndex = -1; }
        else { tg.targetIndex = (long long)dict.size()-1; targetPw = dict.back(); }
        tg.digest = deriveKey(salt, targetPw, N_ROUNDS);
        {
            std::ofstream fo(DATA_DIR + "/dictionary.txt", std::ios::binary);
            for (const auto& w : dict) fo << w << "\n";
            writeTarget(DATA_DIR + "/target.txt", tg);
        }

        // 2) Baseline tuan tu.
        std::vector<double> seqComps;
        long long mc = 0;
        for (int r = 0; r < REPS; r++) {
            auto a = Clock::now();
            sequentialSearch(dict, salt, tg.digest, N_ROUNDS, false, mc);
            auto b = Clock::now();
            seqComps.push_back(ms(a, b));
        }
        Stat sq = dispersion(seqComps);
        log << std::fixed << std::setprecision(1);
        log << "[baseline tuan tu] median T_compute = " << sq.median << " ms (min "
            << sq.vmin << ", max " << sq.vmax << ", IQR " << sq.iqr << ")\n";

        csv << std::fixed << std::setprecision(2);
        csv << n << "," << N_ROUNDS << ",seq,1,none,0," << sq.median << ","
            << sq.vmin << "," << sq.vmax << "," << sq.iqr << "," << sq.stdev
            << ",1.000,1.000\n";

        // 3) Cac cau hinh song song.
        log << std::left << std::setw(9) << "sched" << std::right
            << std::setw(7) << "chunk" << std::setw(5) << "thr"
            << std::setw(12) << "median(ms)" << std::setw(9) << "IQR"
            << std::setw(9) << "speedup" << std::setw(7) << "eff" << "\n";

        for (const auto& sc : SCHEDULES) {
            const std::string& sched = sc.first;
            int chunk = sc.second;
            omp_set_schedule(parseSchedule(sched), chunk);
            for (int p : THREADS) {
                omp_set_num_threads(p);
                std::vector<double> comps;
                for (int r = 0; r < REPS; r++) {
                    auto a = Clock::now();
                    parallelSearch(dict, salt, tg.digest, N_ROUNDS, AGG, mc);
                    auto b = Clock::now();
                    comps.push_back(ms(a, b));
                }
                Stat st = dispersion(comps);
                double speedup = (st.median > 0) ? sq.median / st.median : 0.0;
                double eff = (p > 0) ? speedup / p : 0.0;

                log << std::fixed << std::setprecision(1);
                log << std::left << std::setw(9) << sched << std::right
                    << std::setw(7) << chunk << std::setw(5) << p
                    << std::setw(12) << st.median << std::setw(9) << st.iqr
                    << std::setprecision(2) << std::setw(9) << speedup
                    << std::setw(7) << eff << "\n";

                csv << std::fixed << std::setprecision(2);
                csv << n << "," << N_ROUNDS << ",omp," << p << "," << sched << ","
                    << chunk << "," << st.median << "," << st.vmin << ","
                    << st.vmax << "," << st.iqr << "," << st.stdev << ","
                    << std::setprecision(3) << speedup << "," << eff << "\n";
            }
        }
    }

    // 5) Ghi file ket qua.
    { std::ofstream fo(RESULT_DIR + "/results.csv"); fo << csv.str(); }
    { std::ofstream fo(RESULT_DIR + "/summary.txt"); fo << log.buf.str(); }

    log << "\nDa ghi:\n";
    log << "  - " << RESULT_DIR << "/results.csv  (de ve bieu do Speedup/Efficiency)\n";
    log << "  - " << RESULT_DIR << "/summary.txt  (bang tom tat)\n";
    log << "Du lieu mo phong nam trong thu muc '" << DATA_DIR << "/'.\n";
    return 0;
}
