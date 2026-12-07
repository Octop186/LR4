#include "scenario.h"

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    ScenarioConfig config;
    std::string mode = "both";

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--readers" && i + 1 < argc) config.readers = std::atoi(argv[++i]);
        else if (arg == "--writers" && i + 1 < argc) config.writers = std::atoi(argv[++i]);
        else if (arg == "--iterations" && i + 1 < argc) config.iterations = std::atoi(argv[++i]);
        else if (arg == "--delay-us" && i + 1 < argc) config.delayUs = std::atoi(argv[++i]);
        else if (arg == "--mode" && i + 1 < argc) mode = argv[++i];
        else if (arg == "--help") {
            std::cout << "Использование: task3 [--readers N] [--writers N] [--iterations N] "
                         "[--delay-us N] [--mode both|readers|writers]\n";
            return 0;
        } else {
            std::cerr << "Неизвестный аргумент: " << arg << '\n';
            return 1;
        }
    }

    if (config.readers < 1 || config.writers < 1 || config.iterations < 1 || config.delayUs < 0) {
        std::cerr << "Читатели, писатели и итерации должны быть положительными; задержка неотрицательна.\n";
        return 1;
    }
    if (mode != "both" && mode != "readers" && mode != "writers") {
        std::cerr << "Режим должен быть both, readers или writers.\n";
        return 1;
    }

    bool success = true;
    std::cout << "Задание 3. Проблема читателей и писателей\n";
    if (mode == "both" || mode == "readers") {
        ReaderPriorityLock lock;
        std::cout << "\nПриоритет читателей\n";
        const auto result = runScenario("Приоритет читателей", lock, config);
        printScenarioResult(result);
        success = success && result.valid;
    }
    if (mode == "both" || mode == "writers") {
        WriterPriorityLock lock;
        std::cout << "\nПриоритет писателей\n";
        const auto result = runScenario("Приоритет писателей", lock, config);
        printScenarioResult(result);
        success = success && result.valid;
    }
    return success ? 0 : 2;
}
