#include "common.h"
#include <algorithm>
std::vector<Range> chunking(std::size_t n, std::size_t k) {
    std::vector<Range> b;
    b.reserve(n/k+(n%k!=0));
    for (std::size_t i=0;i<n;) { auto e=i+std::min(k,n-i); b.push_back({i,e}); i=e; }
    return b;
}

