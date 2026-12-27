#include "core/Logger.hpp"

#include <iostream>

#include "core/Constants.hpp"

namespace pixelforge {

Logger::Logger(const std::string& minLevel)
    : minLevel_(parseLevel(minLevel)) {}

LogLevel Logger::parseLevel(const std::string& text) {
    if (text == "error") {
        return LogLevel::Error;
    }
    if (text == "warn") {
        return LogLevel::Warn;
    }
    return LogLevel::Info;
}

void Logger::info(const std::string& message) {
    write(LogLevel::Info, "INFO", message);
}

void Logger::warn(const std::string& message) {
    write(LogLevel::Warn, "WARN", message);
}

void Logger::error(const std::string& message) {
    write(LogLevel::Error, "ERROR", message);
}

void Logger::write(LogLevel level, const char* label, const std::string& message) {
    if (static_cast<int>(level) < static_cast<int>(minLevel_)) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    std::cerr << constants::utcNowIso8601() << " [" << label << "] " << message << '\n';
}

}  // namespace pixelforge
