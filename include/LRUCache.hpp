#ifndef LRU_CACHE_HPP
#define LRU_CACHE_HPP

#include <unordered_map>
#include <list>
#include <string>
#include <shared_mutex>

class LRUCache {
public:
    LRUCache(size_t maxBytes);

    bool get(const std::string &key, std::string &value);
    void put(const std::string &key, const std::string &value);
    void printStats();

private:
    size_t maxSize;
    size_t currentSize;

    std::list<std::pair<std::string,std::string>> cacheList;
    std::unordered_map<std::string,
        std::list<std::pair<std::string,std::string>>::iterator> cacheMap;

    mutable std::shared_mutex cache_mtx;
};

#endif
