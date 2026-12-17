#pragma once

#include "Shell.h"
#include "api/MiniHttpServer.h"

#include <mutex>
#include <sstream>

namespace minios::web {

class MiniOSApi {
public:
    MiniOSApi();
    bool listen(const char* host, int port);

private:
    void handleRequest(const HttpRequest& request, HttpResponse& response);

    std::istringstream terminalInput_;
    std::ostringstream terminalOutput_;
    Shell shell_;
    std::mutex mutex_;
    MiniHttpServer server_;
};

} // namespace minios::web
