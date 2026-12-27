#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

#include "core/Application.hpp"
#include "core/Config.hpp"

namespace {

std::atomic<bool> gStopRequested{false};

void handleSignal(int) {
    gStopRequested.store(true);
}

void printHelp() {
    std::cout
        << "PixelForge C++17 Service Foundation (M04)\n"
        << "Usage: pixelforge_server [--help] [--check-config]\n"
        << "Routes:\n"
        << "  GET /api/v1/health\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    bool checkConfigOnly = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            printHelp();
            return 0;
        }
        if (arg == "--check-config") {
            checkConfigOnly = true;
            continue;
        }
        std::cerr << "Unknown argument: " << arg << '\n';
        return 2;
    }

    pixelforge::ServerConfig config;
    try {
        config = pixelforge::Config::fromEnvironment();
    } catch (const std::exception& ex) {
        std::cerr << "Configuration error: " << ex.what() << '\n';
        return 1;
    }

    if (checkConfigOnly) {
        std::cout << "Config OK: host=" << config.host
                  << " port=" << config.port
                  << " allowedOrigins=" << config.allowedOrigins.size()
                  << " maxBodyBytes=" << config.maxBodyBytes
                  << " locked=" << (config.locked ? "true" : "false")
                  << '\n';
        return 0;
    }

    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    pixelforge::Application app(config);
    std::string startError;
    if (!app.start(startError)) {
        std::cerr << "Startup error: " << startError << '\n';
        return 1;
    }

    while (!gStopRequested.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    app.stop();
    return 0;
}
