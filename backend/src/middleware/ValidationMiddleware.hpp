#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "core/Errors.hpp"
#include "server/Request.hpp"

namespace pixelforge {

class ValidationMiddleware {
public:
    explicit ValidationMiddleware(std::size_t maxBodyBytes);

    std::optional<ApiError> validate(const HttpRequest& request) const;

    static bool isValidJsonObject(const std::string& input, std::string& errorMessage);
    static bool hasPathTraversal(const std::string& path);

private:
    std::size_t maxBodyBytes_;
};

}  // namespace pixelforge
