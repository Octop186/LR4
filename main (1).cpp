#include "stores.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::string fileName = "stores.csv";
    int threadCount = 4;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--file" && i + 1 < argc) fileName = argv[++i];
        else if (arg == "--threads" && i + 1 < argc) threadCount = std::atoi(argv[++i]);
        else if (arg == "--help") {
            std::cout << "Использование: task2 [--file stores.csv] [--threads N]\n";
            return 0;
        } else {
            std::cerr << "Неизвестный аргумент: " << arg << '\n';
            return 1;
        }
    }
    if (threadCount < 1 || threadCount > 256) {
        std::cerr << "Количество потоков должно быть от 1 до 256.\n";
        return 1;
    }

    std::vector<Store> stores;
    std::string error;
    if (!loadStores(fileName, stores, error)) {
        std::cerr << "Ошибка загрузки CSV: " << error << '\n';
        return 1;
    }

    const auto sequentialStart = std::chrono::steady_clock::now();
    const auto sequential = findMatchingStoresSequential(stores);
    const auto sequentialEnd = std::chrono::steady_clock::now();

    const auto parallelStart = std::chrono::steady_clock::now();
    const auto parallel = findMatchingStoresParallel(stores, threadCount);
    const auto parallelEnd = std::chrono::steady_clock::now();

    std::cout << "Задание 2. Магазины на одинаковых улицах в разных населённых пунктах\n";
    std::cout << "Файл: " << fileName << " | Загружено магазинов: " << stores.size() << '\n';
    std::cout << "\nПоследовательный поиск (" << sequential.size() << " магазинов):\n";
    printStores(stores, sequential);
    std::cout << "Время: " << std::chrono::duration<double, std::milli>(sequentialEnd - sequentialStart).count() << " мс\n";

    std::cout << "\nПараллельный поиск (потоков: " << threadCount << ", найдено: " << parallel.size() << "):\n";
    printStores(stores, parallel);
    std::cout << "Время: " << std::chrono::duration<double, std::milli>(parallelEnd - parallelStart).count() << " мс\n";

    if (sequential != parallel) {
        std::cerr << "Ошибка: последовательный и параллельный результаты различаются.\n";
        return 2;
    }
    std::cout << "\nПроверка: результаты совпадают.\n";
    return 0;
}
