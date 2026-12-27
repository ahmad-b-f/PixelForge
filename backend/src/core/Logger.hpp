#pragma once

#include <mutex>
#include <string>

namespace pixelforge {

enum class LogLevel {
    Info,
    Warn,
    Error
};

class Logger {
public:
    explicit Logger(const std::string& minLevel = "info");

    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);

private:
    void write(LogLevel level, const char* label, const std::string& message);
    static LogLevel parseLevel(const std::string& text);

    LogLevel minLevel_;
    std::mutex mutex_;
};

}  // namespace pixelforge
