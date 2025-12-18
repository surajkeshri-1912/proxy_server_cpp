#include "ProxyServer.hpp"
#include "ClientConnection.hpp"
#include <iostream>
#include <atomic>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

static std::atomic<int> requestCount = 0;

ProxyServer::ProxyServer(int port, int threads, size_t cacheBytes)
    : port(port), cache(cacheBytes), pool(threads) {}

void ProxyServer::start() {
    int server_fd, new_socket;
    struct sockaddr_in address{};
    int opt = 1;
    int addrlen = sizeof(address);

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket");
        exit(1);
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(server_fd, 20) < 0) {
        perror("listen");
        exit(1);
    }

    std::cout << "Proxy listening on port " << port << std::endl;

    while (true) {
        new_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) {
            perror("accept");
            continue;
        }

        pool.enqueue([this, new_socket]() {
            handleClient(new_socket);
        });
    }
}

void ProxyServer::handleClient(int clientSocket) {
    ClientConnection client(clientSocket, cache);
    client.handle();

    int count = ++requestCount;
    if (count % 10 == 0) {
        std::cout << "\n========= CACHE METRICS AFTER "
                  << count << " REQUESTS =========\n";
        cache.printStats();
        std::cout << "============================================================\n\n";
    }

    close(clientSocket);
}
