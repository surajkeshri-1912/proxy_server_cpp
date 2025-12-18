#include "LRUCache.hpp"
#include <iostream>
#include <mutex>
#include <shared_mutex>

LRUCache::LRUCache(size_t maxBytes) :
    maxSize(maxBytes), currentSize(0) {}

bool LRUCache::get(const std::string &key, std::string &value) {
    std::unique_lock<std::shared_mutex> lock(cache_mtx);

    auto it = cacheMap.find(key);
    if (it == cacheMap.end())
        return false;

    cacheList.splice(cacheList.begin(), cacheList, it->second);
    value = it->second->second;

    return true;
}

void LRUCache::put(const std::string &key, const std::string &value) {
    std::unique_lock<std::shared_mutex> lock(cache_mtx);

    size_t entrySize = key.size() + value.size();
    if (entrySize > maxSize)
        return;

    auto it = cacheMap.find(key);

    if (it != cacheMap.end()) {
        currentSize -= it->second->second.size();
        it->second->second = value;
        currentSize += value.size();

        cacheList.splice(cacheList.begin(), cacheList, it->second);
        return;
    }

    while (currentSize + entrySize > maxSize) {
        auto &last = cacheList.back();
        currentSize -= last.first.size() + last.second.size();
        cacheMap.erase(last.first);
        cacheList.pop_back();
    }

    cacheList.emplace_front(key, value);
    cacheMap[key] = cacheList.begin();
    currentSize += entrySize;
}

void LRUCache::printStats() {
    std::shared_lock<std::shared_mutex> lock(cache_mtx);

    std::cout << "[LRU] Cache size: " << currentSize
              << "/" << maxSize << " bytes\n";
    std::cout << "[LRU] Entries   : " << cacheMap.size() << "\n";
}
