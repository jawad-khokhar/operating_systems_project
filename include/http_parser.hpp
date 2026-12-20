#pragma once

#include <string>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
};

HttpRequest parse_http_request(const std::string& raw);
std::string build_http_response(int status_code, const std::string& status_text, const std::string& body);
