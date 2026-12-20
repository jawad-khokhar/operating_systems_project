// net_server.cpp - listens on port 8080, reads the request line,
// extracts the path and hands the connection to the thread pool.
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "thread_pool.hpp"
#include "http_handler.h"
#include <memory>

namespace {
std::unique_ptr<ThreadPool> g_pool;
}

static void pool_init(int threads) {
    if (threads < 1) threads = 4;
    g_pool = std::make_unique<ThreadPool>(static_cast<std::size_t>(threads));
}

static void pool_submit(int client_fd, const char* path) {
    std::string req_path = path ? path : "/";
    g_pool->enqueue([client_fd, req_path]() {
        handle_request(client_fd, req_path);
        close(client_fd);
    });
}

static void pool_shutdown() {
    g_pool.reset();
}

static volatile std::sig_atomic_t running = 1;

// Read the first line of the request (max 2047 chars).
static bool read_line(int fd, std::string& s) {
    char c;
    while (s.size() < 2047) {
        ssize_t r = read(fd, &c, 1);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return false;
        if (c == '\n') break;
        if (c != '\r') s += c;
    }
    return !s.empty();
}

// "GET /a.html?x=1 HTTP/1.1" -> "/a.html"
static bool parse(const std::string& line, std::string& path) {
    std::istringstream in(line);
    std::string m, t, v;
    if (!(in >> m >> t >> v) || m != "GET" || t[0] != '/' || t.size() >= 512) return false;
    t = t.substr(0, t.find('?'));
    path = (t == "/") ? "/index.html" : t;
    return true;
}

int net_server_main(int argc, char* argv[]) {
    int threads = (argc > 1 && std::atoi(argv[1]) > 0) ? std::atoi(argv[1]) : 4;
    if (threads > 32) threads = 32;

    signal(SIGPIPE, SIG_IGN);
    struct sigaction sa{};                       // no SA_RESTART: accept() wakes on Ctrl+C
    sa.sa_handler = [](int) { running = 0; };
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    int fd = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(8080);
    if (fd < 0 || bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0 ||
        listen(fd, 128) < 0) {
        std::perror("server setup (is port 8080 in use?)");
        return 1;
    }

    http_set_doc_root("www");
    pool_init(threads);
    std::cout << "Server running on http://localhost:8080 with " << threads
              << " worker threads (Ctrl+C to stop)" << std::endl;

    while (running) {
        sockaddr_in cl{};
        socklen_t len = sizeof cl;
        int c = accept(fd, reinterpret_cast<sockaddr*>(&cl), &len);
        if (c < 0) {
            if (errno != EINTR) std::perror("accept");
            continue;
        }
        timeval tv{5, 0};                        // 5 s limit for silent clients
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);

        std::string line, path;
        if (!read_line(c, line)) { close(c); continue; }
        std::cout << "[" << inet_ntoa(cl.sin_addr) << "] " << line << std::endl;

        if (!parse(line, path)) {
            const char* m = "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
            ssize_t r = write(c, m, std::strlen(m));
            (void)r;
            close(c);
            continue;
        }
        pool_submit(c, path.c_str());            // a worker replies and closes it
    }

    std::cout << "\nShutting down..." << std::endl;
    close(fd);
    pool_shutdown();
    return 0;
}

int main(int argc, char* argv[]) {
    return net_server_main(argc, argv);
}
