#pragma once

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <unordered_map>

namespace pixelforge {

inline std::string asciiLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

struct HttpRequest {
    std::string method;
    std::string rawTarget;
    std::string path;
    std::string query;
    std::string version = "HTTP/1.1";
    std::unordered_map<std::string, std::string> headers;
    std::string body;

    void setHeader(const std::string& name, const std::string& value) {
        headers[asciiLower(name)] = value;
    }

    std::optional<std::string> header(const std::string& name) const {
        const auto it = headers.find(asciiLower(name));
        if (it == headers.end()) {
            return std::nullopt;
        }
        return it->second;
    }
};

}  // namespace pixelforge
