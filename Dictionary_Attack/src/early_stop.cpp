#include "common.h"
EarlyStop::EarlyStop(int ms, Clock::time_point start): limited_(ms>0), deadline_(start+std::chrono::milliseconds(ms)) {}

bool EarlyStop::should_stop(U iter) {
    // Doc co dung chung truoc (re): duoc set boi deadline hoac boi found().
    if (stop_.load(std::memory_order_relaxed)) return true;
    // Chi kiem tra dong ho moi 1024 phan tu de tranh goi Clock::now() moi vong.
    if (limited_ && (iter & U{1023}) == 0 && Clock::now() >= deadline_) {
        stop_.store(true, std::memory_order_relaxed);
        return true;
    }
    return false;
}

void EarlyStop::found(U index) {
    // Giu chi so khop nho nhat de ket qua on dinh giua cac lan chay.
    U cur = match_.load(std::memory_order_relaxed);
    while (index < cur && !match_.compare_exchange_weak(cur, index, std::memory_order_relaxed)) {}
    stop_.store(true, std::memory_order_relaxed);
}

bool EarlyStop::signaled() const { return stop_.load(std::memory_order_relaxed); }
U EarlyStop::match_index() const { return match_.load(std::memory_order_relaxed); }
