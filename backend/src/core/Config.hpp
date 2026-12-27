#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/Constants.hpp"

namespace pixelforge {

struct ServerConfig {
    std::string host = constants::kDefaultHost;
    std::uint16_t port = constants::kDefaultPort;
    std::vector<std::string> allowedOrigins = {
        "http://localhost:8080",
        "http://127.0.0.1:8080"
    };
    std::size_t maxHeaderBytes = constants::kDefaultMaxHeaderBytes;
    std::size_t maxBodyBytes = constants::kDefaultMaxBodyBytes;
    int socketTimeoutMs = constants::kDefaultSocketTimeoutMs;
    bool locked = false;
    std::string logLevel = "info";
};

class Config {
public:
    static ServerConfig fromEnvironment();
    static std::vector<std::string> parseOriginList(const std::string& raw);
};

}  // namespace pixelforge
