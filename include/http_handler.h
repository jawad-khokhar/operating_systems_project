#ifndef HTTP_HANDLER_H
#define HTTP_HANDLER_H

#include <string>

void http_set_doc_root(const std::string &dir);
int handle_request(int client_fd, const std::string &path);

#endif
