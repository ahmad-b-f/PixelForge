#include "server/Router.hpp"

namespace pixelforge {

void Router::addRoute(const std::string& method, const std::string& path, RouteHandler handler) {
    auto& entries = routesByPath_[path];
    for (auto& kv : entries) {
        if (kv.first == method) {
            kv.second = std::move(handler);
            return;
        }
    }
    entries.emplace_back(method, std::move(handler));
}

HttpResponse Router::dispatch(const HttpRequest& request) const {
    const auto it = routesByPath_.find(request.path);
    if (it == routesByPath_.end()) {
        ApiError err;
        err.httpStatus = 404;
        err.code = ErrorCode::NotFound;
        err.message = "The requested resource was not found.";
        return HttpResponse::fromError(err);
    }

    std::string allowed;
    for (const auto& entry : it->second) {
        if (entry.first == request.method) {
            return entry.second(request);
        }
        if (!allowed.empty()) {
            allowed += ", ";
        }
        allowed += entry.first;
    }

    ApiError err;
    err.httpStatus = 405;
    err.code = ErrorCode::BadRequest;
    err.message = "HTTP method is not allowed for this route.";
    HttpResponse response = HttpResponse::fromError(err);
    response.setHeader("Allow", allowed);
    return response;
}

}  // namespace pixelforge
