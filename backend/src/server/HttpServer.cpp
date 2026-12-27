#include "server/HttpServer.hpp"

#if defined(_WIN32)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
#else
#  include <arpa/inet.h>
#  include <netinet/in.h>
#  include <sys/socket.h>
#  include <sys/time.h>
#  include <unistd.h>
#endif

#include <cctype>
#include <cstdint>
#include <limits>
#include <sstream>

namespace pixelforge {
namespace {

#if defined(_WIN32)
using NativeSocket = SOCKET;
constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;

void closeNativeSocket(NativeSocket sock) {
    if (sock != kInvalidSocket) {
        closesocket(sock);
    }
}

bool ensureWinsock() {
    static bool initialized = false;
    static bool ok = false;
    if (!initialized) {
        WSADATA wsaData{};
        ok = (WSAStartup(MAKEWORD(2, 2), &wsaData) == 0);
        initialized = true;
    }
    return ok;
}

void setSocketTimeout(NativeSocket sock, int timeoutMs) {
    DWORD ms = static_cast<DWORD>(timeoutMs);
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&ms), sizeof(ms));
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&ms), sizeof(ms));
}

int recvSome(NativeSocket sock, char* buf, int len) {
    return recv(sock, buf, len, 0);
}

int sendAll(NativeSocket sock, const char* data, std::size_t len) {
    std::size_t sent = 0;
    while (sent < len) {
        const std::size_t chunk = (len - sent) > static_cast<std::size_t>(std::numeric_limits<int>::max())
            ? static_cast<std::size_t>(std::numeric_limits<int>::max())
            : (len - sent);
        const int n = send(sock, data + sent, static_cast<int>(chunk), 0);
        if (n <= 0) {
            return -1;
        }
        sent += static_cast<std::size_t>(n);
    }
    return 0;
}
#else
using NativeSocket = int;
constexpr NativeSocket kInvalidSocket = -1;

void closeNativeSocket(NativeSocket sock) {
    if (sock >= 0) {
        close(sock);
    }
}

bool ensureWinsock() {
    return true;
}

void setSocketTimeout(NativeSocket sock, int timeoutMs) {
    timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

int recvSome(NativeSocket sock, char* buf, int len) {
    return static_cast<int>(recv(sock, buf, static_cast<std::size_t>(len), 0));
}

int sendAll(NativeSocket sock, const char* data, std::size_t len) {
    std::size_t sent = 0;
    while (sent < len) {
        const ssize_t n = send(sock, data + sent, len - sent, 0);
        if (n <= 0) {
            return -1;
        }
        sent += static_cast<std::size_t>(n);
    }
    return 0;
}
#endif

std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r')) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) {
        --end;
    }
    return text.substr(start, end - start);
}

bool parseStrictContentLength(const std::string& raw, std::size_t& out) {
    const std::string cleaned = trim(raw);
    if (cleaned.empty()) {
        return false;
    }
    for (unsigned char ch : cleaned) {
        if (!std::isdigit(ch)) {
            return false;
        }
    }
    try {
        std::size_t consumed = 0;
        const unsigned long long val = std::stoull(cleaned, &consumed, 10);
        if (consumed != cleaned.size() || val > std::numeric_limits<std::size_t>::max()) {
            return false;
        }
        out = static_cast<std::size_t>(val);
        return true;
    } catch (...) {
        return false;
    }
}

}  // namespace

HttpServer::HttpServer(const ServerConfig& config, Logger& logger, RequestDispatcher dispatcher)
    : config_(config),
      logger_(logger),
      dispatcher_(std::move(dispatcher)) {}

HttpServer::~HttpServer() {
    stop();
}

bool HttpServer::parseHttpRequestHead(
    const std::string& head,
    HttpRequest& out,
    std::size_t& contentLengthOut,
    ApiError& errorOut) {
    out = HttpRequest{};
    contentLengthOut = 0;

    std::size_t lineEnd = head.find("\r\n");
    if (lineEnd == std::string::npos) {
        errorOut = ApiError{400, ErrorCode::BadRequest, "Malformed HTTP request line.", std::nullopt, std::nullopt};
        return false;
    }

    const std::string requestLine = head.substr(0, lineEnd);
    const std::size_t sp1 = requestLine.find(' ');
    const std::size_t sp2 = (sp1 == std::string::npos) ? std::string::npos : requestLine.find(' ', sp1 + 1);
    if (sp1 == std::string::npos || sp2 == std::string::npos || requestLine.find(' ', sp2 + 1) != std::string::npos) {
        errorOut = ApiError{400, ErrorCode::BadRequest, "Malformed HTTP request line.", std::nullopt, std::nullopt};
        return false;
    }

    out.method = requestLine.substr(0, sp1);
    out.rawTarget = requestLine.substr(sp1 + 1, sp2 - sp1 - 1);
    out.version = requestLine.substr(sp2 + 1);

    if (out.method.empty() || out.rawTarget.empty() || out.rawTarget.front() != '/' ||
        (out.version != "HTTP/1.1" && out.version != "HTTP/1.0")) {
        errorOut = ApiError{400, ErrorCode::BadRequest, "Unsupported HTTP request line.", std::nullopt, std::nullopt};
        return false;
    }

    const std::size_t qPos = out.rawTarget.find('?');
    if (qPos == std::string::npos) {
        out.path = out.rawTarget;
    } else {
        out.path = out.rawTarget.substr(0, qPos);
        out.query = out.rawTarget.substr(qPos + 1);
    }

    std::size_t cursor = lineEnd + 2;
    while (cursor < head.size()) {
        std::size_t nextEnd = head.find("\r\n", cursor);
        const std::string line = (nextEnd == std::string::npos)
            ? head.substr(cursor)
            : head.substr(cursor, nextEnd - cursor);
        if (line.empty()) {
            break;
        }
        const std::size_t colon = line.find(':');
        if (colon == std::string::npos || colon == 0) {
            errorOut = ApiError{400, ErrorCode::BadRequest, "Malformed HTTP header.", std::nullopt, std::nullopt};
            return false;
        }
        const std::string name = asciiLower(trim(line.substr(0, colon)));
        const std::string value = trim(line.substr(colon + 1));
        if (name == "content-length") {
            if (!parseStrictContentLength(value, contentLengthOut)) {
                errorOut = ApiError{400, ErrorCode::BadRequest, "Invalid Content-Length header.", std::nullopt, std::nullopt};
                return false;
            }
        }
        if (name == "transfer-encoding") {
            errorOut = ApiError{400, ErrorCode::BadRequest, "Transfer-Encoding is not supported.", std::nullopt, std::nullopt};
            return false;
        }
        out.setHeader(name, value);
        if (nextEnd == std::string::npos) {
            break;
        }
        cursor = nextEnd + 2;
    }

    if (out.version == "HTTP/1.1" && !out.header("host").has_value()) {
        errorOut = ApiError{400, ErrorCode::BadRequest, "Missing Host header.", std::nullopt, std::nullopt};
        return false;
    }

    return true;
}

std::string HttpServer::serializeResponse(const HttpResponse& response) {
    std::ostringstream out;
    out << "HTTP/1.1 " << response.statusCode << ' ' << response.reason << "\r\n";
    for (const auto& kv : response.headers) {
        out << kv.first << ": " << kv.second << "\r\n";
    }
    out << "X-Content-Type-Options: nosniff\r\n";
    out << "Content-Length: " << response.body.size() << "\r\n";
    out << "Connection: close\r\n";
    out << "\r\n";
    out << response.body;
    return out.str();
}

bool HttpServer::start(std::string& errorOut) {
    if (running_.load()) {
        return true;
    }
    if (!ensureWinsock()) {
        errorOut = "Failed to initialize platform networking.";
        return false;
    }

    const NativeSocket listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == kInvalidSocket) {
        errorOut = "Failed to create listening socket.";
        return false;
    }

    const int reuse = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(config_.port);
    if (config_.host == "0.0.0.0") {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    } else if (inet_pton(AF_INET, config_.host.c_str(), &addr.sin_addr) != 1) {
        closeNativeSocket(listenSock);
        errorOut = "Invalid bind IPv4 address: " + config_.host;
        return false;
    }

    if (bind(listenSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        closeNativeSocket(listenSock);
        errorOut = "Failed to bind socket on " + config_.host + ":" + std::to_string(config_.port);
        return false;
    }

    if (listen(listenSock, 64) != 0) {
        closeNativeSocket(listenSock);
        errorOut = "Failed to listen on socket.";
        return false;
    }

    sockaddr_in actual{};
#if defined(_WIN32)
    int actualLen = sizeof(actual);
#else
    socklen_t actualLen = sizeof(actual);
#endif
    if (getsockname(listenSock, reinterpret_cast<sockaddr*>(&actual), &actualLen) == 0) {
        boundPort_ = ntohs(actual.sin_port);
    } else {
        boundPort_ = config_.port;
    }

    listenHandle_ = static_cast<std::intptr_t>(listenSock);
    running_.store(true);
    acceptThread_ = std::thread(&HttpServer::acceptLoop, this);
    return true;
}

void HttpServer::stop() {
    if (!running_.exchange(false)) {
        return;
    }
    const NativeSocket sock = static_cast<NativeSocket>(listenHandle_);
    listenHandle_ = -1;
    closeNativeSocket(sock);
    if (acceptThread_.joinable()) {
        acceptThread_.join();
    }
}

void HttpServer::acceptLoop() {
    const NativeSocket listenSock = static_cast<NativeSocket>(listenHandle_);
    while (running_.load()) {
        sockaddr_in clientAddr{};
#if defined(_WIN32)
        int clientLen = sizeof(clientAddr);
#else
        socklen_t clientLen = sizeof(clientAddr);
#endif
        const NativeSocket client = accept(listenSock, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
        if (client == kInvalidSocket) {
            if (!running_.load()) {
                break;
            }
            continue;
        }
        handleClient(static_cast<std::intptr_t>(client));
    }
}

void HttpServer::handleClient(std::intptr_t clientHandle) {
    const NativeSocket client = static_cast<NativeSocket>(clientHandle);
    setSocketTimeout(client, config_.socketTimeoutMs);

    std::string raw;
    raw.reserve(1024);
    char buffer[4096];
    std::size_t headerEnd = std::string::npos;

    while (headerEnd == std::string::npos) {
        const int n = recvSome(client, buffer, static_cast<int>(sizeof(buffer)));
        if (n <= 0) {
            closeNativeSocket(client);
            return;
        }
        raw.append(buffer, static_cast<std::size_t>(n));
        headerEnd = raw.find("\r\n\r\n");
        if (headerEnd == std::string::npos && raw.size() > config_.maxHeaderBytes) {
            const HttpResponse tooLarge = HttpResponse::fromError(
                ApiError{400, ErrorCode::BadRequest, "Request headers exceed maximum size.", std::nullopt, std::nullopt});
            const std::string wire = serializeResponse(tooLarge);
            sendAll(client, wire.data(), wire.size());
            closeNativeSocket(client);
            return;
        }
    }

    if (headerEnd > config_.maxHeaderBytes) {
        const HttpResponse bad = HttpResponse::fromError(
            ApiError{400, ErrorCode::BadRequest, "Request headers exceed maximum size.", std::nullopt, std::nullopt});
        const std::string wire = serializeResponse(bad);
        sendAll(client, wire.data(), wire.size());
        closeNativeSocket(client);
        return;
    }

    HttpRequest request;
    std::size_t contentLength = 0;
    ApiError parseError;
    if (!parseHttpRequestHead(raw.substr(0, headerEnd), request, contentLength, parseError)) {
        const HttpResponse bad = HttpResponse::fromError(parseError);
        const std::string wire = serializeResponse(bad);
        sendAll(client, wire.data(), wire.size());
        closeNativeSocket(client);
        return;
    }

    if (contentLength > config_.maxBodyBytes) {
        const HttpResponse tooLarge = HttpResponse::fromError(
            ApiError{413, ErrorCode::PayloadTooLarge, "Request body exceeds configured maximum size.", std::nullopt, std::nullopt});
        const std::string wire = serializeResponse(tooLarge);
        sendAll(client, wire.data(), wire.size());
        closeNativeSocket(client);
        return;
    }

    const std::size_t bodyStart = headerEnd + 4;
    if (raw.size() > bodyStart) {
        request.body = raw.substr(bodyStart);
    }

    while (request.body.size() < contentLength) {
        const int n = recvSome(client, buffer, static_cast<int>(sizeof(buffer)));
        if (n <= 0) {
            const HttpResponse bad = HttpResponse::fromError(
                ApiError{400, ErrorCode::BadRequest, "Incomplete request body.", std::nullopt, std::nullopt});
            const std::string wire = serializeResponse(bad);
            sendAll(client, wire.data(), wire.size());
            closeNativeSocket(client);
            return;
        }
        request.body.append(buffer, static_cast<std::size_t>(n));
        if (request.body.size() > config_.maxBodyBytes) {
            const HttpResponse tooLarge = HttpResponse::fromError(
                ApiError{413, ErrorCode::PayloadTooLarge, "Request body exceeds configured maximum size.", std::nullopt, std::nullopt});
            const std::string wire = serializeResponse(tooLarge);
            sendAll(client, wire.data(), wire.size());
            closeNativeSocket(client);
            return;
        }
    }

    if (request.body.size() > contentLength) {
        request.body.resize(contentLength);
    }

    const HttpResponse response = dispatcher_(request);
    const std::string wire = serializeResponse(response);
    sendAll(client, wire.data(), wire.size());
    logger_.info(request.method + " " + request.path + " -> " + std::to_string(response.statusCode));
    closeNativeSocket(client);
}

}  // namespace pixelforge
