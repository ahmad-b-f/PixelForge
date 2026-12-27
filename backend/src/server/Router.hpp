#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "server/Request.hpp"
#include "server/Response.hpp"

namespace pixelforge {

using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

class Router {
public:
    void addRoute(const std::string& method, const std::string& path, RouteHandler handler);
    HttpResponse dispatch(const HttpRequest& request) const;

private:
    std::unordered_map<std::string, std::vector<std::pair<std::string, RouteHandler>>> routesByPath_;
};

}  // namespace pixelforge
