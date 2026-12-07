#include "stores.h"

#include <atomic>
#include <cctype>
#include <fstream>
#include <iostream>
#include <thread>

namespace {
std::string trim(std::string value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.erase(value.begin());
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.pop_back();
    return value;
}

std::vector<std::string> splitSemicolon(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                field.push_back('"');
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (ch == ';' && !quoted) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field.push_back(ch);
        }
    }
    fields.push_back(trim(field));
    return fields;
}

bool matchesAnotherLocality(const std::vector<Store>& stores, std::size_t index) {
    for (std::size_t j = 0; j < stores.size(); ++j) {
        if (j != index && stores[index].street == stores[j].street &&
            stores[index].locality != stores[j].locality) {
            return true;
        }
    }
    return false;
}
}

bool loadStores(const std::string& fileName, std::vector<Store>& stores, std::string& error) {
    std::ifstream input(fileName);
    if (!input) {
        error = "Не удалось открыть файл: " + fileName;
        return false;
    }

    std::string line;
    if (!std::getline(input, line)) {
        error = "CSV-файл пустой: " + fileName;
        return false;
    }

    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        const auto fields = splitSemicolon(line);
        if (fields.size() != 4) {
            error = "В строке " + std::to_string(lineNumber) + " должно быть ровно 4 поля, разделённых ';'.";
            return false;
        }
        if (fields[0].empty() || fields[1].empty() || fields[2].empty() || fields[3].empty()) {
            error = "В строке " + std::to_string(lineNumber) + " есть пустое поле.";
            return false;
        }
        stores.push_back({fields[0], fields[1], fields[2], fields[3]});
    }

    if (stores.empty()) {
        error = "В CSV-файле нет записей о магазинах.";
        return false;
    }
    return true;
}

std::vector<std::size_t> findMatchingStoresSequential(const std::vector<Store>& stores) {
    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < stores.size(); ++i) {
        if (matchesAnotherLocality(stores, i)) result.push_back(i);
    }
    return result;
}

std::vector<std::size_t> findMatchingStoresParallel(const std::vector<Store>& stores, int threadCount) {
    if (stores.empty()) return {};
    if (threadCount < 1) threadCount = 1;
    if (threadCount > static_cast<int>(stores.size())) threadCount = static_cast<int>(stores.size());

    std::atomic<std::size_t> nextIndex{0};
    std::vector<unsigned char> matches(stores.size(), 0);
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(threadCount));

    for (int worker = 0; worker < threadCount; ++worker) {
        workers.emplace_back([&] {
            while (true) {
                const std::size_t i = nextIndex.fetch_add(1, std::memory_order_relaxed);
                if (i >= stores.size()) break;
                matches[i] = matchesAnotherLocality(stores, i) ? 1 : 0;
            }
        });
    }
    for (auto& worker : workers) worker.join();

    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < matches.size(); ++i) {
        if (matches[i]) result.push_back(i);
    }
    return result;
}

void printStores(const std::vector<Store>& stores, const std::vector<std::size_t>& indexes) {
    if (indexes.empty()) {
        std::cout << "Подходящих магазинов не найдено.\n";
        return;
    }
    for (const std::size_t index : indexes) {
        const Store& store = stores[index];
        std::cout << "ID: " << store.id << " | Населённый пункт: " << store.locality
                  << " | Улица: " << store.street << " | Дом: " << store.house << '\n';
    }
}
