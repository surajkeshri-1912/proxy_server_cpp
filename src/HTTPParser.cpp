#include "HTTPParser.hpp"

#include <string>
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <iostream>

bool HTTPParser::parse(const std::string &raw, HTTPRequest &req) {
    size_t p1 = raw.find(' ');
    size_t p2 = raw.find(' ', p1 + 1);
    size_t p3 = raw.find("\r\n");

    if (p1 == std::string::npos || p2 == std::string::npos || p3 == std::string::npos)
        return false;

    req.method  = raw.substr(0, p1);
    req.url     = raw.substr(p1 + 1, p2 - p1 - 1);
    req.version = raw.substr(p2 + 1, p3 - p2 - 1);

    req.headers.clear();
    req.host.clear();
    req.path.clear();

    // Parse headers
    size_t pos = p3 + 2;
    while (pos < raw.size()) {
        size_t end = raw.find("\r\n", pos);
        if (end == std::string::npos) break;
        if (end == pos) { // blank line
            pos = end + 2;
            break;
        }

        std::string line = raw.substr(pos, end - pos);
        size_t colon = line.find(':');

        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 1);

            // Trim whitespace
            auto ltrim = [](std::string &s) {
                s.erase(s.begin(), std::find_if(s.begin(), s.end(),
                    [](unsigned char ch){ return !std::isspace(ch); }));
            };
            auto rtrim = [](std::string &s) {
                s.erase(std::find_if(s.rbegin(), s.rend(),
                    [](unsigned char ch){ return !std::isspace(ch); }).base(), s.end());
            };

            ltrim(val);
            rtrim(val);

            req.headers[key] = val;

            if (key == "Host")
                req.host = val;
        }

        pos = end + 2;
    }

    // Special case: CONNECT requests
    if (req.method == "CONNECT") {
        std::string authority = req.url; // e.g., "google.com:443"
        size_t colon = authority.find(':');

        std::string hostPart =
            (colon == std::string::npos)
            ? authority
            : authority.substr(0, colon);

        if (req.host.empty())
            req.host = hostPart;

        return !req.host.empty();
    }

    // For GET: derive host + path from full URL
    req.path = req.url;

    if (req.url.rfind("http://", 0) == 0 ||
        req.url.rfind("https://", 0) == 0)
    {
        size_t schemeEnd = req.url.find("://");
        size_t hostStart = schemeEnd + 3;
        size_t pathStart = req.url.find('/', hostStart);

        if (pathStart == std::string::npos) {
            req.path = "/";
            std::string hostPart = req.url.substr(hostStart);
            if (req.host.empty()) req.host = hostPart;
        }
        else {
            req.path = req.url.substr(pathStart);
            std::string hostPart = req.url.substr(hostStart, pathStart - hostStart);
            if (req.host.empty()) req.host = hostPart;
        }
    }

    if (req.path.empty()) req.path = "/";

    return !req.host.empty();
}

std::string HTTPParser::rebuildRequest(const HTTPRequest &req) {
    std::string out;

    out += req.method + " " + req.path + " " + req.version + "\r\n";
    out += "Host: " + req.host + "\r\n";

    // Forward headers except Host & Connection
    for (const auto &kv : req.headers) {
        if (kv.first == "Host") continue;
        if (kv.first == "Connection") continue;
        out += kv.first + ": " + kv.second + "\r\n";
    }

    out += "Connection: close\r\n\r\n";
    return out;
}
