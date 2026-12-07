#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct Store {
    std::string locality;
    std::string street;
    std::string house;
    std::string id;
};

bool loadStores(const std::string& fileName, std::vector<Store>& stores, std::string& error);
std::vector<std::size_t> findMatchingStoresSequential(const std::vector<Store>& stores);
std::vector<std::size_t> findMatchingStoresParallel(const std::vector<Store>& stores, int threadCount);
void printStores(const std::vector<Store>& stores, const std::vector<std::size_t>& indexes);
