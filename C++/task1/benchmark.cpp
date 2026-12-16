#include "benchmark.h"

#include <algorithm>
#include <atomic>
#include <barrier>
#include <chrono>
#include <iostream>
#include <random>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;

namespace {
class LockGuard {
private:
    ILock& lock_;
public:
    explicit LockGuard(ILock& lock) : lock_(lock) { lock_.lock(); }
    ~LockGuard() { lock_.unlock(); }
    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;
};
}

LockBenchmarkResult benchmarkLock(const std::string& name, ILock& lock,
                                  int threads, int iterations) {
    std::string sharedText;
    sharedText.reserve(static_cast<std::size_t>(threads) * static_cast<std::size_t>(iterations));
    std::barrier startGate(threads + 1);
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(threads));

    for (int workerId = 0; workerId < threads; ++workerId) {
        workers.emplace_back([&, workerId] {
            const auto seed = static_cast<unsigned int>(
                Clock::now().time_since_epoch().count() + workerId * 7919);
            std::mt19937 generator(seed);
            std::uniform_int_distribution<int> distribution(33, 126);
            startGate.arrive_and_wait();

            for (int i = 0; i < iterations; ++i) {
                const char value = static_cast<char>(distribution(generator));
                LockGuard guard(lock);
                sharedText.push_back(value);
            }
        });
    }

    const auto started = Clock::now();
    startGate.arrive_and_wait();
    for (auto& worker : workers) worker.join();
    const auto finished = Clock::now();

    const auto expected = static_cast<std::size_t>(threads) *
                          static_cast<std::size_t>(iterations);
    const bool valid = sharedText.size() == expected &&
        std::all_of(sharedText.begin(), sharedText.end(), [](unsigned char symbol) {
            return symbol >= 33 && symbol <= 126;
        });

    return {name, sharedText.size(),
            std::chrono::duration<double, std::milli>(finished - started).count(), valid};
}

CoordinationBenchmarkResult benchmarkBarrier(int threads, int rounds) {
    std::barrier syncPoint(threads + 1);
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(threads));

    for (int i = 0; i < threads; ++i) {
        workers.emplace_back([&] {
            for (int round = 0; round < rounds; ++round) syncPoint.arrive_and_wait();
        });
    }

    const auto started = Clock::now();
    for (int round = 0; round < rounds; ++round) syncPoint.arrive_and_wait();
    for (auto& worker : workers) worker.join();
    const auto finished = Clock::now();

    return {"Barrier", static_cast<long long>(threads) * rounds,
            std::chrono::duration<double, std::milli>(finished - started).count()};
}

CoordinationBenchmarkResult benchmarkSpinWait(int threads) {
    std::atomic<bool> release{false};
    std::atomic<int> ready{0};
    std::atomic<int> completed{0};
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(threads));

    for (int i = 0; i < threads; ++i) {
        workers.emplace_back([&] {
            ready.fetch_add(1, std::memory_order_release);
            while (!release.load(std::memory_order_acquire)) std::this_thread::yield();
            completed.fetch_add(1, std::memory_order_relaxed);
        });
    }

    while (ready.load(std::memory_order_acquire) != threads) std::this_thread::yield();
    const auto started = Clock::now();
    release.store(true, std::memory_order_release);
    while (completed.load(std::memory_order_acquire) != threads) std::this_thread::yield();
    for (auto& worker : workers) worker.join();
    const auto finished = Clock::now();

    return {"SpinWait", threads,
            std::chrono::duration<double, std::milli>(finished - started).count()};
}

void printLockResult(const LockBenchmarkResult& result) {
    std::cout << result.name << ": операций=" << result.operations
              << ", время=" << result.elapsedMs << " мс, проверка="
              << (result.valid ? "OK" : "ОШИБКА") << '\n';
}

void printCoordinationResult(const CoordinationBenchmarkResult& result) {
    std::cout << result.name << ": завершено фаз/потоков=" << result.completedPhases
              << ", время=" << result.elapsedMs << " мс\n";
}
