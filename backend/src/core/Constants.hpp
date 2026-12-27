#pragma once

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

namespace pixelforge::constants {

constexpr const char* kApiPrefix = "/api/v1";
constexpr const char* kHealthPath = "/api/v1/health";
constexpr const char* kDefaultHost = "127.0.0.1";
constexpr std::uint16_t kDefaultPort = 8081;
constexpr std::size_t kDefaultMaxHeaderBytes = 16384;
constexpr std::size_t kDefaultMaxBodyBytes = 1048576;
constexpr std::size_t kMaxRequestTargetBytes = 2048;
constexpr int kDefaultSocketTimeoutMs = 5000;
constexpr int kMaxJsonNestingDepth = 32;

inline std::string utcNowIso8601() {
    const std::time_t now = std::time(nullptr);
    std::tm utcTm{};
#if defined(_WIN32)
    gmtime_s(&utcTm, &now);
#else
    gmtime_r(&now, &utcTm);
#endif
    std::ostringstream out;
    out << std::put_time(&utcTm, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}

}  // namespace pixelforge::constants
