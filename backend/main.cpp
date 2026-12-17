#include "api/MiniOSApi.h"

#include <cstdlib>
#include <iostream>

int main() {
    constexpr const char* host = "127.0.0.1";
    constexpr int port = 8080;
    minios::web::MiniOSApi api;
    std::cout << "MiniOS Web API listening on http://" << host << ':' << port << '\n';
    std::cout << "Allowed frontend origin: http://localhost:5173\n";
    if (!api.listen(host, port)) {
        std::cerr << "Unable to bind MiniOS Web API to 127.0.0.1:8080.\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
