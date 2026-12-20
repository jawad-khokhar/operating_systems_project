#include "http_handler.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <unistd.h>
#include <sys/socket.h>

static int failures = 0;

void check(const std::string &name, bool condition) {
	if (condition) {
		std::cout << "PASS: " << name <<"\n";
	} else {
		std::cout << "FAIL: " << name <<"\n";
		failures++;
	}
}

std::string run(const std::string &path, int &code) {
	int sv[2];
	socketpair(AF_UNIX, SOCK_STREAM, 0, sv);

	code = handle_request(sv[0], path);
	close(sv[0]);

	std::string out;
	char b[1024];
	ssize_t n;
	while ((n = read(sv[1], b, sizeof b)) > 0) out.append(b, n);
	close(sv[1]);
	return out;
}

int main() {

	system("mkdir -p www");
	system("printf 'Hello World' > www/hello.txt");
	system("printf '<h1>Home</h1>' > www/index.html");
	http_set_doc_root("www");

	int code;
	std::string r;

	r = run("/hello.txt",code);
	check("existing file returns 200", code == 200);
	check("starts with HTTP/1.1 200 OK", r.rfind("HTTP/1.1 200 OK\r\n", 0) == 0);
	check("body contains file text", r.find("Hello World") != std::string::npos);
	check("Content-Length is 11", r.find("Content-Length: 11\r\n") != std::string::npos);

	r = run("/nope.html", code);
	check("missing file returns 404", code == 404);
	check("starts with HTTP/1.1 404 Not Found", r.rfind("HTTP/1.1 404 Not Found\r\n", 0) == 0);

	r = run("/", code);
	check("'/' serves index.html", code == 200 && r.find("<h1>Home</h1>") != std::string::npos);

	r = run("/../http_handler.cpp", code);
	check("path traversal is blocked", code == 404);

	r = run("/www", code);
	check("a folder returns 404", code == 404);

	r = run("/hello.txt?x1", code);
	check("query string is ignored", code == 200);

	if (failures == 0) std::cout << "\nALL TESTS PASSED\n";
	else std::cout << "\n" << failures << " TEST(S) FAILED\n";
	return failures;
}

