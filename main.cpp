#include "benchmark.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    int threads = 4;
    int iterations = 50000;
    int barrierRounds = 1000;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--threads" && i + 1 < argc) threads = std::atoi(argv[++i]);
        else if (arg == "--iterations" && i + 1 < argc) iterations = std::atoi(argv[++i]);
        else if (arg == "--barrier-rounds" && i + 1 < argc) barrierRounds = std::atoi(argv[++i]);
        else if (arg == "--help") {
            std::cout << "Использование: task1 [--threads N] [--iterations N] [--barrier-rounds N]\n";
            return 0;
        } else {
            std::cerr << "Неизвестный аргумент: " << arg << '\n';
            return 1;
        }
    }

    if (threads < 1 || threads > 256 || iterations < 1 || barrierRounds < 1) {
        std::cerr << "Параметры должны быть положительными; threads не больше 256.\n";
        return 1;
    }

    std::cout << "Задание 1. Генерация случайных ASCII-символов в потоках\n";
    std::cout << "Потоков: " << threads << ", символов на поток: " << iterations << "\n\n";

    MutexLock mutex;
    SemaphoreLock semaphore;
    SpinLock spin;
    MonitorLock monitor;

    struct BenchmarkCase {
        const char* name;
        ILock* lock;
    };

    const std::array<BenchmarkCase, 4> cases{{
        {"Mutex", &mutex},
        {"Semaphore", &semaphore},
        {"SpinLock", &spin},
        {"Monitor", &monitor}
    }};

    std::array<LockBenchmarkResult, 4> results;
    for (std::size_t i = 0; i < cases.size(); ++i) {
        results[i] = benchmarkLock(cases[i].name, *cases[i].lock, threads, iterations);
    }

    bool allValid = true;
    for (const auto& result : results) {
        printLockResult(result);
        allValid = allValid && result.valid;
    }

    std::cout << "\nОтдельные механизмы координации (их время не является прямым сравнением блокировок):\n";
    printCoordinationResult(benchmarkBarrier(threads, barrierRounds));
    printCoordinationResult(benchmarkSpinWait(threads));

    return allValid ? 0 : 2;
}
