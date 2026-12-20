#include "http_handler.h"
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/socket.h>

static std::string g_doc_root = "www";

void http_set_doc_root(const std::string &dir) { g_doc_root = dir; }

static bool send_all(int fd, const char *buf, size_t len) {
	size_t sent = 0;
	while (sent < len) {
		ssize_t n = send(fd, buf + sent, len - sent, MSG_NOSIGNAL);
		if (n <= 0) return false;
		sent += (size_t)n;
	}
	return true;
}

static std::string content_type(const std::string &p) {
	size_t dot = p.rfind('.');
	if (dot == std::string::npos) return "application/octet-stream";
	std::string e = p.substr(dot);
	if (e == ".html" || e == ".htm") return "text/html";
	if (e == ".txt") return "text/plain";
	if (e == ".css") return "text/css";
	if (e == ".js") return "application/javascript";
	if (e == ".png") return "image/png";
	if (e == ".jpg" || e == ".jpeg") return "image/jpeg";
	return "application/octet-stream";
}

static int send_404(int fd) {
	const std::string body = "<h1>404 Not Found</h1>";
	std::string resp = "HTTP/1.1 404 Not Found\r\n"
			   "Content-Type: text/html\r\n"
			   "Content-Length: " + std::to_string(body.size()) + "\r\n"
			   "Connection: close\r\n"
			   "\r\n" + body;
	send_all(fd, resp.c_str(), resp.size());
	return 404;
}

int handle_request(int client_fd, const std::string &path) {

	if (path.empty() || path[0] != '/') return send_404(client_fd);

	std::string req = path;

	size_t q = req.find('?');
	if (q != std::string::npos) req.erase(q);

	if (req == "/") req = "/index.html";

	if (req.find("..") != std::string::npos) return send_404(client_fd);

	std::string full = g_doc_root + req;

	struct stat st;
	if (stat(full.c_str(), &st) != 0 || !S_ISREG(st.st_mode))
		return send_404(client_fd);

	int fd = open(full.c_str(), O_RDONLY);
	if (fd < 0) return send_404(client_fd);

	std::string hdr = "HTTP/1.1 200 OK\r\n"
			  "Content-Type: " + content_type(req) + "\r\n"
			  "Content-Length: " + std::to_string((long long)st.st_size)+ "\r\n"
			  "Connection: close\r\n"
			  "\r\n";
	bool ok = send_all(client_fd, hdr.c_str(), hdr.size());

	char buf[4096];
	ssize_t n;
	while (ok && (n = read(fd, buf,sizeof buf)) > 0) {
		ok = send_all(client_fd, buf, (size_t)n);
	}

	close(fd);
	return 200;
}
