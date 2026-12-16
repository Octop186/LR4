#include "locks.h"
#include <thread>

void MutexLock::lock() { mutex_.lock(); }
void MutexLock::unlock() { mutex_.unlock(); }

void SemaphoreLock::lock() { semaphore_.acquire(); }
void SemaphoreLock::unlock() { semaphore_.release(); }

void SpinLock::lock() {
    while (flag_.test_and_set(std::memory_order_acquire)) {
        std::this_thread::yield();
    }
}

void SpinLock::unlock() {
    flag_.clear(std::memory_order_release);
}

void MonitorLock::lock() {
    std::unique_lock<std::mutex> lock(mutex_);
    condition_.wait(lock, [this] { return !occupied_; });
    occupied_ = true;
}

void MonitorLock::unlock() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        occupied_ = false;
    }
    condition_.notify_one();
}
