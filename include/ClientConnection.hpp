#ifndef CLIENT_CONNECTION_HPP
#define CLIENT_CONNECTION_HPP

#include <string>
#include "LRUCache.hpp"
#include "HTTPParser.hpp"   // you can include here or in .cpp

class ClientConnection {
public:
    ClientConnection(int sock, LRUCache &cache);

    void handle();

private:
    int sock;
    LRUCache &cache;

    std::string readRequest();
    void forwardToServer(const std::string &reqRaw);

    // NEW: handle HTTPS CONNECT
    void handleConnectTunnel(const HTTPRequest &req);
};

#endif
