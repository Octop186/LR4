#pragma once

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <semaphore>

class ILock {
public:
    virtual ~ILock() = default;
    virtual void lock() = 0;
    virtual void unlock() = 0;
};

class MutexLock final : public ILock {
private:
    std::mutex mutex_;
public:
    void lock() override;
    void unlock() override;
};

class SemaphoreLock final : public ILock {
private:
    std::counting_semaphore<1> semaphore_{1};
public:
    void lock() override;
    void unlock() override;
};

class SpinLock final : public ILock {
private:
    std::atomic_flag flag_ = ATOMIC_FLAG_INIT;
public:
    void lock() override;
    void unlock() override;
};

class MonitorLock final : public ILock {
private:
    std::mutex mutex_;
    std::condition_variable condition_;
    bool occupied_ = false;
public:
    void lock() override;
    void unlock() override;
};
