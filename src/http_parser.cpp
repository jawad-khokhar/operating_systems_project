#include "http_parser.hpp"

#include <sstream>

HttpRequest parse_http_request(const std::string& raw) {
    HttpRequest req{};
    std::istringstream iss(raw);
    iss >> req.method >> req.path >> req.version;
    return req;
}

std::string build_http_response(int status_code, const std::string& status_text, const std::string& body) {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << status_code << " " << status_text << "\r\n"
        << "Content-Type: text/plain; charset=utf-8\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;
    return oss.str();
}
