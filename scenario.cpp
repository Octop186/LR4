#include "scenario.h"

#include <atomic>
#include <barrier>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

namespace {
class ReadGuard {
    IRWLock& lock_;
public:
    explicit ReadGuard(IRWLock& lock) : lock_(lock) { lock_.lockRead(); }
    ~ReadGuard() { lock_.unlockRead(); }
    ReadGuard(const ReadGuard&) = delete;
    ReadGuard& operator=(const ReadGuard&) = delete;
};

class WriteGuard {
    IRWLock& lock_;
public:
    explicit WriteGuard(IRWLock& lock) : lock_(lock) { lock_.lockWrite(); }
    ~WriteGuard() { lock_.unlockWrite(); }
    WriteGuard(const WriteGuard&) = delete;
    WriteGuard& operator=(const WriteGuard&) = delete;
};
}

ScenarioResult runScenario(const std::string&, IRWLock& lock, const ScenarioConfig& config) {
    long long sharedValue = 0;
    std::atomic<long long> readOperations{0};
    std::atomic<long long> writeOperations{0};
    std::atomic<long long> readChecksum{0};
    std::atomic<int> readersInside{0};
    std::atomic<bool> writerInside{false};
    std::atomic<int> violations{0};

    std::barrier startGate(config.readers + config.writers + 1);
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(config.readers + config.writers));
    const auto started = std::chrono::steady_clock::now();

    for (int i = 0; i < config.readers; ++i) {
        workers.emplace_back([&] {
            startGate.arrive_and_wait();
            for (int j = 0; j < config.iterations; ++j) {
                ReadGuard guard(lock);
                readersInside.fetch_add(1, std::memory_order_acq_rel);
                if (writerInside.load(std::memory_order_acquire)) violations.fetch_add(1);
                const long long current = sharedValue;
                readChecksum.fetch_add(current, std::memory_order_relaxed);
                if (config.delayUs > 0) std::this_thread::sleep_for(std::chrono::microseconds(config.delayUs));
                readersInside.fetch_sub(1, std::memory_order_acq_rel);
                readOperations.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (int i = 0; i < config.writers; ++i) {
        workers.emplace_back([&] {
            startGate.arrive_and_wait();
            for (int j = 0; j < config.iterations; ++j) {
                WriteGuard guard(lock);
                if (writerInside.exchange(true, std::memory_order_acq_rel) ||
                    readersInside.load(std::memory_order_acquire) != 0) {
                    violations.fetch_add(1, std::memory_order_relaxed);
                }
                ++sharedValue;
                if (config.delayUs > 0) std::this_thread::sleep_for(std::chrono::microseconds(config.delayUs));
                writerInside.store(false, std::memory_order_release);
                writeOperations.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    startGate.arrive_and_wait();
    for (auto& worker : workers) worker.join();
    const auto finished = std::chrono::steady_clock::now();

    ScenarioResult result;
    result.readOperations = readOperations.load();
    result.writeOperations = writeOperations.load();
    result.finalValue = sharedValue;
    result.readChecksum = readChecksum.load();
    result.violations = violations.load();
    result.elapsedMs = std::chrono::duration<double, std::milli>(finished - started).count();
    result.valid = result.readOperations == static_cast<long long>(config.readers) * config.iterations &&
                   result.writeOperations == static_cast<long long>(config.writers) * config.iterations &&
                   result.finalValue == static_cast<long long>(config.writers) * config.iterations &&
                   result.violations == 0;
    return result;
}

void printScenarioResult(const ScenarioResult& result) {
    std::cout << "Операций чтения: " << result.readOperations << '\n'
              << "Операций записи: " << result.writeOperations << '\n'
              << "Итоговое значение: " << result.finalValue << '\n'
              << "Контрольная сумма чтений: " << result.readChecksum << '\n'
              << "Нарушений взаимного исключения: " << result.violations << '\n'
              << "Время выполнения: " << result.elapsedMs << " мс\n"
              << "Проверка: " << (result.valid ? "УСПЕШНО" : "ОШИБКА") << '\n';
}
