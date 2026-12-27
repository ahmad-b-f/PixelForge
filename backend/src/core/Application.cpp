#include "core/Application.hpp"

#include "core/Constants.hpp"

namespace pixelforge {

Application::Application(ServerConfig config)
    : config_(std::move(config)),
      logger_(config_.logLevel),
      cors_(config_.allowedOrigins),
      validator_(config_.maxBodyBytes),
      server_(config_, logger_, [this](const HttpRequest& req) { return handleRequest(req); }) {
    registerRoutes();
}

void Application::registerRoutes() {
    router_.addRoute("GET", constants::kHealthPath, [this](const HttpRequest&) {
        const std::string data =
            std::string("{\"status\":\"ok\",\"locked\":") +
            (config_.locked ? "true" : "false") +
            ",\"timestamp\":\"" + constants::utcNowIso8601() + "\"}";
        return HttpResponse::okJson(data, 200);
    });
}

HttpResponse Application::handleRequest(const HttpRequest& request) const {
    HttpResponse corsResponse;
    if (cors_.handle(request, corsResponse)) {
        return corsResponse;
    }

    if (const auto validationError = validator_.validate(request); validationError.has_value()) {
        HttpResponse errResp = HttpResponse::fromError(*validationError);
        // Preserve CORS headers only for previously verified allowed origins.
        for (const auto& kv : corsResponse.headers) {
            errResp.setHeader(kv.first, kv.second);
        }
        return errResp;
    }

    HttpResponse response = router_.dispatch(request);
    for (const auto& kv : corsResponse.headers) {
        response.setHeader(kv.first, kv.second);
    }
    return response;
}

bool Application::start(std::string& errorOut) {
    if (!server_.start(errorOut)) {
        return false;
    }
    logger_.info("PixelForge M04 service listening on http://" + config_.host + ":" + std::to_string(server_.boundPort()));
    return true;
}

void Application::stop() {
    server_.stop();
}

std::uint16_t Application::boundPort() const {
    return server_.boundPort();
}

}  // namespace pixelforge
