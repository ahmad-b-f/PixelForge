#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>

#include "core/Config.hpp"
#include "core/Logger.hpp"
#include "server/Request.hpp"
#include "server/Response.hpp"

namespace pixelforge {

using RequestDispatcher = std::function<HttpResponse(const HttpRequest&)>;

class HttpServer {
public:
    HttpServer(const ServerConfig& config, Logger& logger, RequestDispatcher dispatcher);
    ~HttpServer();

    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;

    // Bind socket and start accepting in a background thread.
    bool start(std::string& errorOut);
    void stop();

    bool isRunning() const { return running_.load(); }
    std::uint16_t boundPort() const { return boundPort_; }

    // Exposed for deterministic parsing tests.
    static bool parseHttpRequestHead(
        const std::string& head,
        HttpRequest& out,
        std::size_t& contentLengthOut,
        ApiError& errorOut);
    static std::string serializeResponse(const HttpResponse& response);

private:
    void acceptLoop();
    void handleClient(std::intptr_t clientHandle);

    ServerConfig config_;
    Logger& logger_;
    RequestDispatcher dispatcher_;
    std::atomic<bool> running_{false};
    std::intptr_t listenHandle_ = -1;
    std::uint16_t boundPort_ = 0;
    std::thread acceptThread_;
};

}  // namespace pixelforge
