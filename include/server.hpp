#pragma once

#include "thread_pool.hpp"

#include <atomic>
#include <cstdint>
#include <string>

class HttpServer {
public:
    HttpServer(std::uint16_t port, std::size_t worker_threads);
    ~HttpServer();

    void start();
    void stop();

private:
    void handle_client(int client_fd);

    std::uint16_t port_;
    ThreadPool pool_;
    int listen_fd_{-1};
    std::atomic<bool> running_{false};
};
