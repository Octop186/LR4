#pragma once

#include "locks.h"
#include <cstddef>
#include <string>

struct LockBenchmarkResult {
    std::string name;
    std::size_t operations = 0;
    double elapsedMs = 0.0;
    bool valid = false;
};

struct CoordinationBenchmarkResult {
    std::string name;
    long long completedPhases = 0;
    double elapsedMs = 0.0;
};

LockBenchmarkResult benchmarkLock(const std::string& name, ILock& lock,
                                  int threads, int iterations);
CoordinationBenchmarkResult benchmarkBarrier(int threads, int rounds);
CoordinationBenchmarkResult benchmarkSpinWait(int threads);
void printLockResult(const LockBenchmarkResult& result);
void printCoordinationResult(const CoordinationBenchmarkResult& result);
