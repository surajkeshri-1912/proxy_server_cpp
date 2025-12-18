#include "ClientConnection.hpp"
#include "HTTPParser.hpp"

#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <iostream>
#include <algorithm>
#include <cstring>

ClientConnection::ClientConnection(int sock, LRUCache &cache)
    : sock(sock), cache(cache) {}

void ClientConnection::handle() {
    std::string reqRaw = readRequest();

    if (reqRaw.empty()) {
        std::cout << "[Client] Empty request.\n";
        return;
    }

    forwardToServer(reqRaw);
}

/* --------------------------------------------------------------------------
   Read one HTTP request (sufficient for curl, browsers send small headers)
-------------------------------------------------------------------------- */
std::string ClientConnection::readRequest() {
    char buffer[4096];
    int bytes = recv(sock, buffer, sizeof(buffer), 0);

    if (bytes <= 0)
        return "";

    return std::string(buffer, bytes);
}

/* --------------------------------------------------------------------------
   NEW: HTTPS CONNECT TUNNEL LOGIC
-------------------------------------------------------------------------- */
void ClientConnection::handleConnectTunnel(const HTTPRequest &req) {
    std::string host = req.url;   // example: "www.google.com:443"
    std::string port = "443";

    size_t colon = host.find(':');
    if (colon != std::string::npos) {
        port = host.substr(colon + 1);
        host = host.substr(0, colon);
    }

    // Resolve address
    struct addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int err = getaddrinfo(host.c_str(), port.c_str(), &hints, &res);
    if (err != 0) {
        std::cerr << "[CONNECT] getaddrinfo: " << gai_strerror(err) << "\n";
        return;
    }

    int remoteSock = -1;

    for (auto p = res; p != nullptr; p = p->ai_next) {
        remoteSock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (remoteSock < 0) continue;
        if (connect(remoteSock, p->ai_addr, p->ai_addrlen) == 0)
            break;

        close(remoteSock);
        remoteSock = -1;
    }

    freeaddrinfo(res);

    if (remoteSock < 0) {
        std::cerr << "[CONNECT] Failed to connect to " << host << ":" << port << "\n";
        return;
    }

    // Respond to client that tunnel is established
    const char okResp[] =
        "HTTP/1.1 200 Connection Established\r\n"
        "Proxy-Agent: CppProxy/1.0\r\n"
        "\r\n";

    send(sock, okResp, sizeof(okResp) - 1, 0);

    std::cout << "[CONNECT] Tunnel opened for " << host << ":" << port << "\n";

    // Now tunnel bytes in both directions
    char buffer[8192];

    while (true) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sock, &fds);
        FD_SET(remoteSock, &fds);

        int maxfd = std::max(sock, remoteSock) + 1;

        int sel = select(maxfd, &fds, nullptr, nullptr, nullptr);
        if (sel <= 0) break;

        // Client --> Remote
        if (FD_ISSET(sock, &fds)) {
            ssize_t n = recv(sock, buffer, sizeof(buffer), 0);
            if (n <= 0) break;
            ssize_t sent = 0;
            while (sent < n) {
                ssize_t s = send(remoteSock, buffer + sent, n - sent, 0);
                if (s <= 0) break;
                sent += s;
            }
        }

        // Remote --> Client
        if (FD_ISSET(remoteSock, &fds)) {
            ssize_t n = recv(remoteSock, buffer, sizeof(buffer), 0);
            if (n <= 0) break;
            ssize_t sent = 0;
            while (sent < n) {
                ssize_t s = send(sock, buffer + sent, n - sent, 0);
                if (s <= 0) break;
                sent += s;
            }
        }
    }

    close(remoteSock);
    std::cout << "[CONNECT] Tunnel closed\n";
}

/* --------------------------------------------------------------------------
   HTTP GET forwarding with caching
-------------------------------------------------------------------------- */
void ClientConnection::forwardToServer(const std::string &reqRaw) {
    HTTPRequest req;
    if (!HTTPParser::parse(reqRaw, req)) {
        std::cerr << "[Proxy] Parse failed.\n";
        return;
    }

    /* -------------------------
       CONNECT (HTTPS tunneling)
    -------------------------- */
    if (req.method == "CONNECT") {
        handleConnectTunnel(req);
        return;
    }

    /* -------------------------
       Only GET is allowed for caching
    -------------------------- */
    if (req.method != "GET") {
        std::cerr << "[Proxy] Unsupported: " << req.method << "\n";
        return;
    }

    std::string cacheKey = req.method + " " + req.host + req.path;
    std::string cached;

    // 1. CACHE CHECK
    if (cache.get(cacheKey, cached)) {
        std::cout << "[Proxy] CACHE HIT: " << cacheKey << "\n";

        size_t remain = cached.size();
        const char *ptr = cached.data();

        while (remain > 0) {
            ssize_t s = send(sock, ptr, remain, 0);
            if (s <= 0) return;
            ptr += s;
            remain -= s;
        }
        return;
    }

    std::cout << "[Proxy] CACHE MISS: " << cacheKey << "\n";

    /* -------------------------
       Connect to origin server
    -------------------------- */
    struct addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int err = getaddrinfo(req.host.c_str(), "80", &hints, &res);
    if (err != 0) {
        std::cerr << "[Proxy] getaddrinfo failed: " << gai_strerror(err) << "\n";
        return;
    }

    int remoteSock = -1;
    for (auto p = res; p != nullptr; p = p->ai_next) {
        remoteSock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (remoteSock < 0) continue;
        if (connect(remoteSock, p->ai_addr, p->ai_addrlen) == 0)
            break;
        close(remoteSock);
        remoteSock = -1;
    }

    freeaddrinfo(res);

    if (remoteSock < 0) {
        std::cerr << "[Proxy] Could not connect to " << req.host << "\n";
        return;
    }

    std::string outbound = HTTPParser::rebuildRequest(req);
    const char *outPtr = outbound.data();
    size_t outRemain = outbound.size();

    while (outRemain > 0) {
        ssize_t s = send(remoteSock, outPtr, outRemain, 0);
        if (s <= 0) {
            close(remoteSock);
            return;
        }
        outPtr += s;
        outRemain -= s;
    }

    /* -------------------------
       4. Read response + forward + cache
    -------------------------- */
    std::string fullResp;
    char buffer[4096];

    while (true) {
        ssize_t n = recv(remoteSock, buffer, sizeof(buffer), 0);
        if (n <= 0) break;

        fullResp.append(buffer, n);

        ssize_t sent = 0;
        while (sent < n) {
            ssize_t s = send(sock, buffer + sent, n - sent, 0);
            if (s <= 0) {
                close(remoteSock);
                return;
            }
            sent += s;
        }
    }

    close(remoteSock);

    if (!fullResp.empty()) {
        cache.put(cacheKey, fullResp);
        std::cout << "[Proxy] Stored in cache (" << fullResp.size() << " bytes)\n";
    }
}
