#define WIN32_LEAN_AND_MEAN
#include "api/MiniHttpServer.h"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace minios::web {
namespace {

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::string decode(const std::string& value) {
    std::string result;
    result.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            const int high = hexDigit(value[i + 1]), low = hexDigit(value[i + 2]);
            if (high >= 0 && low >= 0) { result.push_back(static_cast<char>(high * 16 + low)); i += 2; continue; }
        }
        result.push_back(value[i] == '+' ? ' ' : value[i]);
    }
    return result;
}

std::map<std::string, std::string> parseQuery(const std::string& value) {
    std::map<std::string, std::string> result;
    std::size_t start = 0;
    while (start <= value.size()) {
        const auto end = value.find('&', start);
        const std::string part = value.substr(start, end == std::string::npos ? end : end - start);
        const auto equal = part.find('=');
        result[decode(part.substr(0, equal))] = equal == std::string::npos ? "" : decode(part.substr(equal + 1));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return result;
}

const char* reason(int status) {
    switch (status) {
        case 200: return "OK"; case 201: return "Created"; case 204: return "No Content";
        case 400: return "Bad Request"; case 403: return "Forbidden"; case 404: return "Not Found";
        case 405: return "Method Not Allowed"; case 409: return "Conflict";
        case 413: return "Payload Too Large"; default: return "Internal Server Error";
    }
}

bool sendAll(SOCKET socket, const std::string& text) {
    std::size_t sent = 0;
    while (sent < text.size()) {
        const int count = send(socket, text.data() + sent,
                               static_cast<int>(std::min<std::size_t>(text.size() - sent, 1 << 20)), 0);
        if (count <= 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}

bool readRequest(SOCKET socket, HttpRequest& request, int& failureStatus) {
    constexpr std::size_t maxHeaders = 64 * 1024;
    constexpr std::size_t maxBody = 1024 * 1024;
    std::string data;
    char buffer[8192];
    std::size_t headersEnd = std::string::npos;
    while ((headersEnd = data.find("\r\n\r\n")) == std::string::npos) {
        const int count = recv(socket, buffer, sizeof(buffer), 0);
        if (count <= 0) return false;
        data.append(buffer, static_cast<std::size_t>(count));
        if (data.size() > maxHeaders) { failureStatus = 413; return false; }
    }

    std::istringstream input(data.substr(0, headersEnd));
    std::string line, target, version;
    if (!std::getline(input, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::istringstream first(line);
    if (!(first >> request.method >> target >> version) || version.rfind("HTTP/", 0) != 0) return false;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string key = lower(line.substr(0, colon)), value = line.substr(colon + 1);
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.erase(value.begin());
        request.headers[key] = value;
    }
    const auto question = target.find('?');
    request.path = decode(target.substr(0, question));
    if (question != std::string::npos) request.query = parseQuery(target.substr(question + 1));
    std::size_t length = 0;
    const auto found = request.headers.find("content-length");
    if (found != request.headers.end()) {
        try { length = static_cast<std::size_t>(std::stoull(found->second)); }
        catch (...) { failureStatus = 400; return false; }
    }
    if (length > maxBody) { failureStatus = 413; return false; }
    request.body = data.substr(headersEnd + 4);
    while (request.body.size() < length) {
        const int count = recv(socket, buffer, sizeof(buffer), 0);
        if (count <= 0) return false;
        request.body.append(buffer, static_cast<std::size_t>(count));
    }
    request.body.resize(length);
    return true;
}

void writeResponse(SOCKET socket, HttpResponse& response) {
    response.headers.emplace("Content-Type", "application/json; charset=utf-8");
    response.headers["Content-Length"] = std::to_string(response.body.size());
    response.headers["Connection"] = "close";
    response.headers.emplace("X-Content-Type-Options", "nosniff");
    response.headers.emplace("Cache-Control", "no-store");
    std::ostringstream output;
    output << "HTTP/1.1 " << response.status << ' ' << reason(response.status) << "\r\n";
    for (const auto& [key, value] : response.headers) output << key << ": " << value << "\r\n";
    output << "\r\n" << response.body;
    sendAll(socket, output.str());
}

} // namespace

bool MiniHttpServer::listen(const char* host, int port, const Handler& handler) {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    const SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) { WSACleanup(); return false; }
    BOOL exclusive = TRUE;
    setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
               reinterpret_cast<const char*>(&exclusive), sizeof(exclusive));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<u_short>(port));
    if (inet_pton(AF_INET, host, &address.sin_addr) != 1 ||
        bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR ||
        ::listen(listener, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(listener); WSACleanup(); return false;
    }
    for (;;) {
        const SOCKET client = accept(listener, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;
        HttpRequest request;
        HttpResponse response;
        int failureStatus = 400;
        if (readRequest(client, request, failureStatus)) {
            try { handler(request, response); }
            catch (...) { response.status = 500; response.body = "{\"error\":\"Unhandled backend error\"}"; }
        } else {
            response.status = failureStatus;
            response.body = failureStatus == 413 ? "{\"error\":\"Request is too large\"}" : "{\"error\":\"Malformed HTTP request\"}";
        }
        writeResponse(client, response);
        shutdown(client, SD_BOTH);
        closesocket(client);
    }
}

} // namespace minios::web
