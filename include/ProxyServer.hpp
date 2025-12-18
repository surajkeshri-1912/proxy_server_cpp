#ifndef PROXY_SERVER_HPP
#define PROXY_SERVER_HPP

#include "LRUCache.hpp"
#include "ThreadPool.hpp"

class ProxyServer {
public:
    ProxyServer(int port, int threads, size_t cacheBytes);

    void start();
    void handleClient(int clientSocket);

private:
    int port;
    LRUCache cache;
    ThreadPool pool;
};

#endif
