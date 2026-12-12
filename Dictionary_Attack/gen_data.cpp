// ============================================================================
//  gen_data.cpp - BO SINH DU LIEU MO PHONG (chay rieng, truoc khi do tim).
//
//  Sinh ra 2 file:
//    - dictionary.txt : danh sach n ung vien (moi dong mot chuoi)
//    - target.txt     : thong tin muc tieu (salt, N, digest can do)
//
//  Dam bao tu dien & muc tieu la NHAT QUAN giua ban tuan tu va song song:
//  ca hai deu doc cung 2 file nay.
//
//  Cach dung:
//    gen_data <n> <N> <mode> <seed> <out_dir>
//      n     : so ung vien trong tu dien        (vd 1000000)
//      N     : so vong key-stretching           (vd 1000)
//      mode  : found | miss                      (mac dinh found)
//              found -> muc tieu la ung vien CUOI tu dien (vi tri co dinh)
//              miss  -> muc tieu KHONG co trong tu dien (de quet toan bo)
//      seed  : seed sinh ngau nhien              (mac dinh 12345)
//      out_dir: thu muc xuat                     (mac dinh "data")
//
//  Vi du:
//    gen_data 1000000 1000 miss 12345 data
// ============================================================================
#include "common.hpp"
#include <iostream>
#include <cstdlib>
#include <filesystem>

int main(int argc, char** argv) {
    size_t n        = (argc > 1) ? std::strtoull(argv[1], nullptr, 10) : 1000000;
    int    N        = (argc > 2) ? std::atoi(argv[2]) : 1000;
    std::string mode= (argc > 3) ? argv[3] : "found";
    unsigned seed   = (argc > 4) ? (unsigned)std::strtoul(argv[4], nullptr, 10) : 12345u;
    std::string dir = (argc > 5) ? argv[5] : "data";

    const std::string salt = "s@lt_demo_2026";

    std::cout << "[gen_data] n=" << n << " N=" << N << " mode=" << mode
              << " seed=" << seed << " out=" << dir << "\n";

    // Tao thu muc xuat neu chua co.
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);

    // 1) Sinh tu dien.
    std::vector<std::string> dict = generateDictionary(n, seed);

    // 2) Chon muc tieu.
    Target t;
    t.salt = salt;
    t.N    = N;
    t.mode = mode;
    std::string targetPw;
    if (mode == "miss") {
        targetPw = "__khong_co_trong_tu_dien__";
        t.targetIndex = -1;
    } else {
        // vi tri co dinh: ung vien cuoi cung -> moi cau hinh do deu cong bang
        t.targetIndex = dict.empty() ? -1 : (long long)dict.size() - 1;
        targetPw = dict.empty() ? "abc123" : dict.back();
    }
    t.digest = deriveKey(salt, targetPw, N);

    // 3) Ghi file.
    std::string dictPath   = dir + "/dictionary.txt";
    std::string targetPath = dir + "/target.txt";

    std::ofstream out(dictPath, std::ios::binary);
    if (!out) { std::cerr << "Loi: khong ghi duoc " << dictPath << "\n"; return 1; }
    for (const auto& w : dict) out << w << "\n";
    out.close();

    if (!writeTarget(targetPath, t)) {
        std::cerr << "Loi: khong ghi duoc " << targetPath << "\n"; return 1;
    }

    std::cout << "[gen_data] da ghi " << dict.size() << " ung vien -> " << dictPath << "\n";
    std::cout << "[gen_data] digest dich = " << toHex(t.digest) << " -> " << targetPath << "\n";
    return 0;
}
