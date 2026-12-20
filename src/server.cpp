#include "server.hpp"
#include "http_parser.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

HttpServer::HttpServer(std::uint16_t port, std::size_t worker_threads)
    : port_(port), pool_(worker_threads) {}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::start() {
    listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) {
        std::perror("socket");
        return;
    }

    int opt = 1;
    ::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port_);

    if (::bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("bind");
        ::close(listen_fd_);
        listen_fd_ = -1;
        return;
    }

    if (::listen(listen_fd_, SOMAXCONN) < 0) {
        std::perror("listen");
        ::close(listen_fd_);
        listen_fd_ = -1;
        return;
    }

    running_.store(true);
    std::cout << "HTTP server listening on port " << port_
              << " with " << pool_.worker_count() << " worker threads\n";

    while (running_.load()) {
        int client_fd = ::accept(listen_fd_, nullptr, nullptr);
        if (client_fd < 0) {
            if (!running_.load()) {
                break;
            }
            continue;
        }

        pool_.enqueue([this, client_fd]() { handle_client(client_fd); });
    }
}

void HttpServer::stop() {
    bool expected = true;
    if (!running_.compare_exchange_strong(expected, false)) {
        return;
    }

    if (listen_fd_ >= 0) {
        ::shutdown(listen_fd_, SHUT_RDWR);
        ::close(listen_fd_);
        listen_fd_ = -1;
    }
}

void HttpServer::handle_client(int client_fd) {
    char buffer[4096];
    ssize_t bytes_read = ::recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (bytes_read <= 0) {
        ::close(client_fd);
        return;
    }

    buffer[bytes_read] = '\0';
    HttpRequest req = parse_http_request(buffer);

    std::string response;
    if (req.method == "GET" && req.path == "/health") {
        response = build_http_response(200, "OK", "healthy\n");
    } else if (req.method == "GET" && req.path == "/") {
        response = build_http_response(200, "OK", "OS HTTP Handler running\n");
    } else {
        response = build_http_response(404, "Not Found", "route not found\n");
    }

    std::size_t total_sent = 0;
    while (total_sent < response.size()) {
        ssize_t sent = ::send(client_fd, response.data() + total_sent, response.size() - total_sent, 0);
        if (sent <= 0) {
            break;
        }
        total_sent += static_cast<std::size_t>(sent);
    }

    ::close(client_fd);
}
