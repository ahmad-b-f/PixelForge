#include "middleware/CorsMiddleware.hpp"

namespace pixelforge {

CorsMiddleware::CorsMiddleware(const std::vector<std::string>& allowedOrigins) {
    for (const auto& origin : allowedOrigins) {
        if (!origin.empty() && origin != "*") {
            allowedOrigins_.insert(origin);
        }
    }
}

bool CorsMiddleware::isAllowedOrigin(const std::string& origin) const {
    return allowedOrigins_.find(origin) != allowedOrigins_.end();
}

void CorsMiddleware::applyCorsHeaders(const std::string& origin, HttpResponse& response) const {
    response.setHeader("Access-Control-Allow-Origin", origin);
    response.setHeader("Vary", "Origin");
    response.setHeader("Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS");
    response.setHeader("Access-Control-Allow-Headers", "Authorization, Content-Type");
}

bool CorsMiddleware::handle(const HttpRequest& request, HttpResponse& response) const {
    const auto origin = request.header("origin");
    if (!origin.has_value() || origin->empty()) {
        if (request.method == "OPTIONS") {
            response = HttpResponse::noContent();
            return true;
        }
        return false;
    }

    if (!isAllowedOrigin(*origin)) {
        ApiError err;
        err.httpStatus = 403;
        err.code = ErrorCode::Forbidden;
        err.message = "Origin is not permitted to access this service.";
        response = HttpResponse::fromError(err);
        response.setHeader("Vary", "Origin");
        return true;
    }

    if (request.method == "OPTIONS") {
        response = HttpResponse::noContent();
        applyCorsHeaders(*origin, response);
        return true;
    }

    applyCorsHeaders(*origin, response);
    return false;
}

}  // namespace pixelforge
