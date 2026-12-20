#include "server.hpp"

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <thread>

namespace {
HttpServer* g_server = nullptr;

void signal_handler(int) {
    if (g_server != nullptr) {
        g_server->stop();
    }
}
} // namespace

int main(int argc, char* argv[]) {
    std::uint16_t port = 8080;
    if (argc > 1) {
        int parsed = std::atoi(argv[1]);
        if (parsed > 0 && parsed <= 65535) {
            port = static_cast<std::uint16_t>(parsed);
        }
    }

    unsigned int hw = std::thread::hardware_concurrency();
    std::size_t workers = (hw == 0) ? 4 : static_cast<std::size_t>(hw);

    HttpServer server(port, workers);
    g_server = &server;

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    server.start();
    return 0;
}
