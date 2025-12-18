#include "ProxyServer.hpp"

int main() {
    ProxyServer server(8080, 8, 200 * (1 << 20)); // 200MB cache
    server.start();
}
/* To Run
cd proxy_server_cpp
mkdir build
cd build
cmake ..
make

curl -x http://localhost:8080 http://example.com -o /dev/null -s -w "Time: %{time_total}\n"
curl -x http://localhost:8080 http://example.com -o /dev/null -s -w "Time: %{time_total}\n"
curl -x http://localhost:8080 http://example.com -o /dev/null -s -w "Time: %{time_total}\n"

*/
