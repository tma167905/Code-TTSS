#include "common.h"
// Deterministic numerical workload. No hashes or credential inputs.
U compute(U x, int rounds) {
    for (int j=0;j<rounds;++j) {
        x ^= x >> 13;
        x *= 6364136223846793005ULL;
        x ^= x << 17;
        x += 1442695040888963407ULL;
    }
    return x;
}

