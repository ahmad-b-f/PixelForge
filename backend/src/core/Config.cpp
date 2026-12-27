#include "core/Config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <limits>
#include <stdexcept>

namespace pixelforge {
namespace {

std::string trimCopy(const std::string& value) {
    std::size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    std::size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(start, end - start);
}

std::string toLowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

const char* readEnv(const char* name) {
    return std::getenv(name);
}

std::size_t parsePositiveSize(const char* value, std::size_t fallback, const char* varName) {
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    std::size_t consumed = 0;
    const std::string text = trimCopy(value);
    const unsigned long long parsed = std::stoull(text, &consumed, 10);
    if (consumed != text.size() || parsed == 0 || parsed > std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument(std::string("Invalid positive integer for ") + varName);
    }
    return static_cast<std::size_t>(parsed);
}

bool parseBool(const char* value, bool fallback, const char* varName) {
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    const std::string lower = toLowerCopy(trimCopy(value));
    if (lower == "true" || lower == "1" || lower == "yes") {
        return true;
    }
    if (lower == "false" || lower == "0" || lower == "no") {
        return false;
    }
    throw std::invalid_argument(std::string("Invalid boolean for ") + varName);
}

}  // namespace

std::vector<std::string> Config::parseOriginList(const std::string& raw) {
    std::vector<std::string> origins;
    std::size_t start = 0;
    while (start <= raw.size()) {
        const std::size_t comma = raw.find(',', start);
        const std::string token = trimCopy(
            comma == std::string::npos ? raw.substr(start) : raw.substr(start, comma - start));
        if (!token.empty()) {
            if (token == "*") {
                throw std::invalid_argument("Wildcard '*' is forbidden in PIXELFORGE_ALLOWED_ORIGINS");
            }
            origins.push_back(token);
        }
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    return origins;
}

ServerConfig Config::fromEnvironment() {
    ServerConfig config;

    if (const char* host = readEnv("PIXELFORGE_HOST"); host != nullptr && *host != '\0') {
        config.host = trimCopy(host);
    }

    if (const char* portStr = readEnv("PIXELFORGE_PORT"); portStr != nullptr && *portStr != '\0') {
        const std::size_t portVal = parsePositiveSize(portStr, config.port, "PIXELFORGE_PORT");
        if (portVal > 65535) {
            throw std::invalid_argument("PIXELFORGE_PORT must be between 1 and 65535");
        }
        config.port = static_cast<std::uint16_t>(portVal);
    }

    if (const char* origins = readEnv("PIXELFORGE_ALLOWED_ORIGINS"); origins != nullptr && *origins != '\0') {
        config.allowedOrigins = parseOriginList(origins);
    }

    config.maxHeaderBytes = parsePositiveSize(
        readEnv("PIXELFORGE_MAX_HEADER_BYTES"), config.maxHeaderBytes, "PIXELFORGE_MAX_HEADER_BYTES");
    config.maxBodyBytes = parsePositiveSize(
        readEnv("PIXELFORGE_MAX_BODY_BYTES"), config.maxBodyBytes, "PIXELFORGE_MAX_BODY_BYTES");

    const std::size_t timeoutVal = parsePositiveSize(
        readEnv("PIXELFORGE_SOCKET_TIMEOUT_MS"),
        static_cast<std::size_t>(config.socketTimeoutMs),
        "PIXELFORGE_SOCKET_TIMEOUT_MS");
    if (timeoutVal > 600000) {
        throw std::invalid_argument("PIXELFORGE_SOCKET_TIMEOUT_MS exceeds 600000 ms");
    }
    config.socketTimeoutMs = static_cast<int>(timeoutVal);

    config.locked = parseBool(readEnv("PIXELFORGE_LOCKED"), config.locked, "PIXELFORGE_LOCKED");

    if (const char* level = readEnv("PIXELFORGE_LOG_LEVEL"); level != nullptr && *level != '\0') {
        const std::string lower = toLowerCopy(trimCopy(level));
        if (lower != "info" && lower != "warn" && lower != "error") {
            throw std::invalid_argument("PIXELFORGE_LOG_LEVEL must be info, warn or error");
        }
        config.logLevel = lower;
    }

    return config;
}

}  // namespace pixelforge
