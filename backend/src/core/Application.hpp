#pragma once

#include <atomic>
#include <string>

#include "core/Config.hpp"
#include "core/Logger.hpp"
#include "middleware/CorsMiddleware.hpp"
#include "middleware/ValidationMiddleware.hpp"
#include "server/HttpServer.hpp"
#include "server/Router.hpp"

namespace pixelforge {

class Application {
public:
    explicit Application(ServerConfig config);

    HttpResponse handleRequest(const HttpRequest& request) const;
    bool start(std::string& errorOut);
    void stop();
    std::uint16_t boundPort() const;
    const ServerConfig& config() const { return config_; }

private:
    void registerRoutes();

    ServerConfig config_;
    Logger logger_;
    CorsMiddleware cors_;
    ValidationMiddleware validator_;
    Router router_;
    HttpServer server_;
};

}  // namespace pixelforge
