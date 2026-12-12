// ============================================================================
//  common.hpp  - thanh phan dung chung cho ca ba chuong trinh:
//    gen_data (sinh du lieu), dict_seq (tuan tu), dict_omp (song song).
//  Bao gom: SHA-256, ham dan xuat khoa H, doc/ghi du lieu, do thoi gian.
//  Du lieu mo phong, phuc vu bai tap mon hoc.
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <array>
#include <string>
#include <vector>
#include <random>
#include <chrono>
#include <fstream>
#include <sstream>

// ----------------------------------------------------------------------------
//  SHA-256 (chuan FIPS 180-4), cai dat gon, header-only.
// ----------------------------------------------------------------------------
namespace sha256 {

using Digest = std::array<uint8_t, 32>;

inline uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

inline Digest hash(const uint8_t* data, size_t len) {
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                     0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    uint64_t bitLen = (uint64_t)len * 8;
    size_t totalLen = len + 1;
    while (totalLen % 64 != 56) totalLen++;
    totalLen += 8;

    std::vector<uint8_t> msg(totalLen, 0);
    std::memcpy(msg.data(), data, len);
    msg[len] = 0x80;
    for (int i = 0; i < 8; i++)
        msg[totalLen - 1 - i] = (uint8_t)((bitLen >> (8 * i)) & 0xff);

    for (size_t off = 0; off < totalLen; off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t)msg[off+4*i]<<24 | (uint32_t)msg[off+4*i+1]<<16 |
                   (uint32_t)msg[off+4*i+2]<<8 | (uint32_t)msg[off+4*i+3];
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15]>>3);
            uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19)  ^ (w[i-2]>>10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t S1 = rotr(e,6)^rotr(e,11)^rotr(e,25);
            uint32_t ch = (e&f)^(~e&g);
            uint32_t t1 = hh+S1+ch+K[i]+w[i];
            uint32_t S0 = rotr(a,2)^rotr(a,13)^rotr(a,22);
            uint32_t maj = (a&b)^(a&c)^(b&c);
            uint32_t t2 = S0+maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    Digest out{};
    for (int i = 0; i < 8; i++) {
        out[4*i]  =(uint8_t)(h[i]>>24); out[4*i+1]=(uint8_t)(h[i]>>16);
        out[4*i+2]=(uint8_t)(h[i]>>8);  out[4*i+3]=(uint8_t)(h[i]);
    }
    return out;
}

} // namespace sha256

using Digest = sha256::Digest;

// ----------------------------------------------------------------------------
//  Ham dan xuat khoa: H(w, salt, N) = SHA256 lap N vong tren (salt || w).
//  N la so vong key-stretching. DUNG CHUNG cho ca sinh du lieu lan do tim.
// ----------------------------------------------------------------------------
inline Digest deriveKey(const std::string& salt, const std::string& pw, int N) {
    if (N < 1) N = 1;
    std::string first = salt + pw;
    Digest d = sha256::hash(reinterpret_cast<const uint8_t*>(first.data()), first.size());
    for (int i = 1; i < N; i++) d = sha256::hash(d.data(), d.size());
    return d;
}

// ----------------------------------------------------------------------------
//  Tien ich hex.
// ----------------------------------------------------------------------------
inline std::string toHex(const Digest& d) {
    static const char* hx = "0123456789abcdef";
    std::string s; s.reserve(64);
    for (uint8_t x : d) { s.push_back(hx[x>>4]); s.push_back(hx[x&0xf]); }
    return s;
}
inline Digest fromHex(const std::string& s) {
    Digest d{};
    for (int i = 0; i < 32 && 2*i+1 < (int)s.size(); i++) {
        auto v = [](char c)->int{
            if (c>='0'&&c<='9') return c-'0';
            if (c>='a'&&c<='f') return c-'a'+10;
            if (c>='A'&&c<='F') return c-'A'+10;
            return 0;
        };
        d[i] = (uint8_t)((v(s[2*i])<<4) | v(s[2*i+1]));
    }
    return d;
}

// ----------------------------------------------------------------------------
//  Doc tu dien tu file (moi dong mot ung vien).
// ----------------------------------------------------------------------------
inline std::vector<std::string> readDictionary(const std::string& path) {
    std::vector<std::string> dict;
    std::ifstream in(path, std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) dict.push_back(line);
    }
    return dict;
}

// ----------------------------------------------------------------------------
//  Thong tin muc tieu (luu trong file target), dung chung giua cac chuong trinh.
// ----------------------------------------------------------------------------
struct Target {
    std::string salt;
    int         N = 1;
    std::string mode;          // "found" hoac "miss"
    long long   targetIndex = -1;
    Digest      digest{};
};

inline bool writeTarget(const std::string& path, const Target& t) {
    std::ofstream out(path);
    if (!out) return false;
    out << "salt "          << t.salt        << "\n";
    out << "N "             << t.N           << "\n";
    out << "mode "          << t.mode        << "\n";
    out << "target_index "  << t.targetIndex << "\n";
    out << "digest "        << toHex(t.digest) << "\n";
    return true;
}

inline bool readTarget(const std::string& path, Target& t) {
    std::ifstream in(path);
    if (!in) return false;
    std::string key, line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        ss >> key;
        if (key == "salt")              ss >> t.salt;
        else if (key == "N")            ss >> t.N;
        else if (key == "mode")         ss >> t.mode;
        else if (key == "target_index") ss >> t.targetIndex;
        else if (key == "digest") { std::string hx; ss >> hx; t.digest = fromHex(hx); }
    }
    return true;
}

// ----------------------------------------------------------------------------
//  Do thoi gian.
// ----------------------------------------------------------------------------
using Clock = std::chrono::steady_clock;
inline double ms(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

// ----------------------------------------------------------------------------
//  Sinh tu dien kiem thu (mo phong). Co seed de tai lap.
//  DUNG CHUNG cho gen_data va benchmark de dam bao cung mot bo du lieu.
// ----------------------------------------------------------------------------
inline std::vector<std::string> generateDictionary(size_t n, unsigned seed) {
    std::mt19937 rng(seed);
    const std::string charset = "abcdefghijklmnopqrstuvwxyz0123456789";
    std::uniform_int_distribution<int> lenDist(4, 8);
    std::uniform_int_distribution<int> chDist(0, (int)charset.size() - 1);
    std::vector<std::string> dict;
    dict.reserve(n);
    for (size_t i = 0; i < n; i++) {
        int L = lenDist(rng);
        std::string w; w.reserve(L);
        for (int j = 0; j < L; j++) w.push_back(charset[chDist(rng)]);
        dict.push_back(std::move(w));
    }
    return dict;
}

// ----------------------------------------------------------------------------
//  Tim kiem TUAN TU. Tra ve chi so khop dau tien, -1 neu khong co.
//  DUNG CHUNG cho dict_seq va benchmark.
// ----------------------------------------------------------------------------
inline long long sequentialSearch(const std::vector<std::string>& dict,
                                  const std::string& salt,
                                  const Digest& targetDigest,
                                  int N, bool earlyExit,
                                  long long& matchCount) {
    long long foundIndex = -1, count = 0;
    for (size_t i = 0; i < dict.size(); i++) {
        Digest d = deriveKey(salt, dict[i], N);     // phan nang
        if (d == targetDigest) {
            count++;
            if (foundIndex < 0) foundIndex = (long long)i;
            if (earlyExit) break;
        }
    }
    matchCount = count;
    return foundIndex;
}

// ----------------------------------------------------------------------------
//  Tim kiem SONG SONG (OpenMP). Chi co khi bien dich voi -fopenmp (_OPENMP).
//  DUNG CHUNG cho dict_omp va benchmark.
// ----------------------------------------------------------------------------
#ifdef _OPENMP
#include <omp.h>

inline omp_sched_t parseSchedule(const std::string& s) {
    if (s == "dynamic") return omp_sched_dynamic;
    if (s == "guided")  return omp_sched_guided;
    return omp_sched_static;
}

inline long long parallelSearch(const std::vector<std::string>& dict,
                                const std::string& salt,
                                const Digest& targetDigest,
                                int N, const std::string& agg,
                                long long& matchCount) {
    const long long n = (long long)dict.size();
    long long foundIndex = n, count = 0;    // sentinel = n

    if (agg == "atomic") {
        // Gop qua vung critical (chi chay khi gap khop -> hiem).
        #pragma omp parallel for schedule(runtime)
        for (long long i = 0; i < n; i++) {
            Digest d = deriveKey(salt, dict[(size_t)i], N);
            if (d == targetDigest) {
                #pragma omp critical
                { count++; if (i < foundIndex) foundIndex = i; }
            }
        }
    } else {
        // Gop bang reduction: moi luong giu ban sao rieng, runtime tu gop.
        #pragma omp parallel for schedule(runtime) \
                reduction(min:foundIndex) reduction(+:count)
        for (long long i = 0; i < n; i++) {
            Digest d = deriveKey(salt, dict[(size_t)i], N);
            if (d == targetDigest) {
                count++;
                if (i < foundIndex) foundIndex = i;
            }
        }
    }
    matchCount = count;
    return (foundIndex == n) ? -1 : foundIndex;
}
#endif // _OPENMP
