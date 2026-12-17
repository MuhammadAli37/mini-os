#pragma once

#include <functional>
#include <map>
#include <string>

namespace minios::web {

struct HttpRequest {
    std::string method;
    std::string path;
    std::map<std::string, std::string> query;
    std::map<std::string, std::string> headers;
    std::string body;
};

struct HttpResponse {
    int status{200};
    std::map<std::string, std::string> headers;
    std::string body;
};

class MiniHttpServer {
public:
    using Handler = std::function<void(const HttpRequest&, HttpResponse&)>;
    bool listen(const char* host, int port, const Handler& handler);
};

} // namespace minios::web
