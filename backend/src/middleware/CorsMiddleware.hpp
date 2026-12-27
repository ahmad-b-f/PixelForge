#pragma once

#include <string>
#include <unordered_set>
#include <vector>

#include "server/Request.hpp"
#include "server/Response.hpp"

namespace pixelforge {

class CorsMiddleware {
public:
    explicit CorsMiddleware(const std::vector<std::string>& allowedOrigins);

    bool isAllowedOrigin(const std::string& origin) const;

    // Returns true if the request was short-circuited (preflight 204 or disallowed origin 403).
    bool handle(const HttpRequest& request, HttpResponse& response) const;

private:
    void applyCorsHeaders(const std::string& origin, HttpResponse& response) const;

    std::unordered_set<std::string> allowedOrigins_;
};

}  // namespace pixelforge
