#if defined(_WIN32)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
#else
#  include <arpa/inet.h>
#  include <netinet/in.h>
#  include <sys/socket.h>
#  include <unistd.h>
#endif

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

#include "core/Application.hpp"
#include "core/Config.hpp"
#include "server/HttpServer.hpp"

namespace {

int gTestsRun = 0;
int gTestsFailed = 0;

void expect(bool condition, const std::string& label) {
    ++gTestsRun;
    if (!condition) {
        ++gTestsFailed;
        std::cerr << "FAIL: " << label << '\n';
    }
}

std::string getHeaderValue(const pixelforge::HttpResponse& response, const std::string& name) {
    for (const auto& kv : response.headers) {
        if (pixelforge::asciiLower(kv.first) == pixelforge::asciiLower(name)) {
            return kv.second;
        }
    }
    return "";
}

bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

std::string sendRawTcp(std::uint16_t port, const std::string& rawRequest) {
#if defined(_WIN32)
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        throw std::runtime_error("socket() failed");
    }
#else
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        throw std::runtime_error("socket() failed");
    }
#endif
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
#if defined(_WIN32)
        closesocket(sock);
#else
        close(sock);
#endif
        throw std::runtime_error("connect() failed");
    }

    send(sock, rawRequest.data(), static_cast<int>(rawRequest.size()), 0);

    std::string response;
    char buf[4096];
    while (true) {
#if defined(_WIN32)
        const int n = recv(sock, buf, static_cast<int>(sizeof(buf)), 0);
#else
        const int n = static_cast<int>(recv(sock, buf, sizeof(buf), 0));
#endif
        if (n <= 0) {
            break;
        }
        response.append(buf, static_cast<std::size_t>(n));
    }

#if defined(_WIN32)
    closesocket(sock);
#else
    close(sock);
#endif
    return response;
}

pixelforge::ServerConfig makeTestConfig() {
    pixelforge::ServerConfig cfg;
    cfg.host = "127.0.0.1";
    cfg.port = 0;
    cfg.allowedOrigins = {"http://localhost:8080"};
    cfg.maxBodyBytes = 128;
    cfg.maxHeaderBytes = 4096;
    cfg.socketTimeoutMs = 3000;
    cfg.locked = false;
    cfg.logLevel = "error";
    return cfg;
}

void testConfigRejectsWildcard() {
    bool threw = false;
    try {
        (void)pixelforge::Config::parseOriginList("http://localhost:8080, *");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, "Config::parseOriginList rejects wildcard '*'");

    const auto parsed = pixelforge::Config::parseOriginList(" http://localhost:8080 , http://127.0.0.1:8080 ");
    expect(parsed.size() == 2 && parsed[0] == "http://localhost:8080" && parsed[1] == "http://127.0.0.1:8080",
           "Config::parseOriginList trims comma-separated origins");
}

void testHealthAndEnvelope(const pixelforge::Application& app) {
    pixelforge::HttpRequest req;
    req.method = "GET";
    req.rawTarget = "/api/v1/health";
    req.path = "/api/v1/health";

    const auto res = app.handleRequest(req);
    expect(res.statusCode == 200, "GET /api/v1/health returns 200");
    expect(contains(res.body, "\"success\":true"), "health envelope has success:true");
    expect(contains(res.body, "\"status\":\"ok\""), "health data has status:ok");
    expect(contains(res.body, "\"locked\":false"), "health data has locked:false");
    expect(contains(res.body, "\"error\":null"), "health envelope has error:null");
    expect(!contains(res.body, "PixelForge") && !contains(res.body, "backend"),
           "health response exposes no internal paths");
}

void testCorsPolicies(const pixelforge::Application& app) {
    pixelforge::HttpRequest allowedGet;
    allowedGet.method = "GET";
    allowedGet.rawTarget = "/api/v1/health";
    allowedGet.path = "/api/v1/health";
    allowedGet.setHeader("Origin", "http://localhost:8080");
    const auto allowedRes = app.handleRequest(allowedGet);
    expect(allowedRes.statusCode == 200, "Allowed Origin GET succeeds");
    expect(getHeaderValue(allowedRes, "Access-Control-Allow-Origin") == "http://localhost:8080",
           "Allowed Origin echoed in ACAO");
    expect(getHeaderValue(allowedRes, "Vary") == "Origin", "Allowed Origin sets Vary: Origin");

    pixelforge::HttpRequest allowedPreflight;
    allowedPreflight.method = "OPTIONS";
    allowedPreflight.rawTarget = "/api/v1/health";
    allowedPreflight.path = "/api/v1/health";
    allowedPreflight.setHeader("Origin", "http://localhost:8080");
    const auto preflightRes = app.handleRequest(allowedPreflight);
    expect(preflightRes.statusCode == 204, "Allowed Origin OPTIONS returns 204");
    expect(getHeaderValue(preflightRes, "Access-Control-Allow-Origin") == "http://localhost:8080",
           "Allowed Origin OPTIONS sets ACAO");

    pixelforge::HttpRequest deniedGet;
    deniedGet.method = "GET";
    deniedGet.rawTarget = "/api/v1/health";
    deniedGet.path = "/api/v1/health";
    deniedGet.setHeader("Origin", "https://evil.example");
    const auto deniedRes = app.handleRequest(deniedGet);
    expect(deniedRes.statusCode == 403, "Disallowed Origin GET returns 403");
    expect(contains(deniedRes.body, "\"code\":\"FORBIDDEN\""), "Disallowed Origin GET error code is FORBIDDEN");
    expect(getHeaderValue(deniedRes, "Access-Control-Allow-Origin").empty(),
           "Disallowed Origin GET omits ACAO header");

    pixelforge::HttpRequest deniedPreflight;
    deniedPreflight.method = "OPTIONS";
    deniedPreflight.rawTarget = "/api/v1/health";
    deniedPreflight.path = "/api/v1/health";
    deniedPreflight.setHeader("Origin", "https://evil.example");
    const auto deniedOptRes = app.handleRequest(deniedPreflight);
    expect(deniedOptRes.statusCode == 403, "Disallowed Origin OPTIONS returns 403");
    expect(getHeaderValue(deniedOptRes, "Access-Control-Allow-Origin").empty(),
           "Disallowed Origin OPTIONS omits ACAO header");
}

void testValidationAndRouting(const pixelforge::Application& app) {
    // Malformed JSON
    pixelforge::HttpRequest badJson;
    badJson.method = "POST";
    badJson.rawTarget = "/api/v1/projects";
    badJson.path = "/api/v1/projects";
    badJson.setHeader("Content-Type", "application/json");
    badJson.body = "{\"title\": }";
    const auto badJsonRes = app.handleRequest(badJson);
    expect(badJsonRes.statusCode == 400 && contains(badJsonRes.body, "BAD_REQUEST"),
           "Malformed JSON rejected with 400 BAD_REQUEST");

    // Non-object JSON root
    pixelforge::HttpRequest arrJson;
    arrJson.method = "POST";
    arrJson.rawTarget = "/api/v1/projects";
    arrJson.path = "/api/v1/projects";
    arrJson.setHeader("Content-Type", "application/json");
    arrJson.body = "[1,2,3]";
    expect(app.handleRequest(arrJson).statusCode == 400, "Non-object JSON root rejected with 400");

    // Path traversal
    pixelforge::HttpRequest traversal;
    traversal.method = "GET";
    traversal.rawTarget = "/api/v1/../etc";
    traversal.path = "/api/v1/../etc";
    expect(app.handleRequest(traversal).statusCode == 400, "Path traversal rejected with 400");

    // Oversized body
    pixelforge::HttpRequest big;
    big.method = "POST";
    big.rawTarget = "/api/v1/projects";
    big.path = "/api/v1/projects";
    big.setHeader("Content-Type", "application/json");
    big.body = std::string("{\"data\":\"") + std::string(200, 'a') + "\"}";
    const auto bigRes = app.handleRequest(big);
    expect(bigRes.statusCode == 413 && contains(bigRes.body, "PAYLOAD_TOO_LARGE"),
           "Oversized body rejected with 413 PAYLOAD_TOO_LARGE");

    // Unknown route
    pixelforge::HttpRequest missing;
    missing.method = "GET";
    missing.rawTarget = "/api/v1/does-not-exist";
    missing.path = "/api/v1/does-not-exist";
    const auto missingRes = app.handleRequest(missing);
    expect(missingRes.statusCode == 404 && contains(missingRes.body, "NOT_FOUND"),
           "Unknown path returns 404 NOT_FOUND");

    // Disallowed method on known route
    pixelforge::HttpRequest wrongMethod;
    wrongMethod.method = "DELETE";
    wrongMethod.rawTarget = "/api/v1/health";
    wrongMethod.path = "/api/v1/health";
    const auto wrongMethodRes = app.handleRequest(wrongMethod);
    expect(wrongMethodRes.statusCode == 405, "Wrong method on /api/v1/health returns 405");
    expect(getHeaderValue(wrongMethodRes, "Allow") == "GET", "405 sets Allow: GET");
}

void testRequestHeadParser() {
    pixelforge::HttpRequest req;
    std::size_t cl = 0;
    pixelforge::ApiError err;
    expect(!pixelforge::HttpServer::parseHttpRequestHead("BADLINE", req, cl, err) && err.httpStatus == 400,
           "Malformed raw request line rejected with 400");
    expect(!pixelforge::HttpServer::parseHttpRequestHead("GET /api/v1/health HTTP/1.1\r\n", req, cl, err) &&
               err.httpStatus == 400,
           "HTTP/1.1 missing Host header rejected with 400");
    expect(pixelforge::HttpServer::parseHttpRequestHead(
               "GET /api/v1/health HTTP/1.1\r\nHost: 127.0.0.1\r\n", req, cl, err),
           "Valid HTTP/1.1 head parses");
}

void testLiveLoopbackServer() {
    pixelforge::Application app(makeTestConfig());
    std::string startErr;
    if (!app.start(startErr)) {
        std::cerr << "FAIL: Could not start loopback server: " << startErr << '\n';
        ++gTestsRun;
        ++gTestsFailed;
        return;
    }

    const std::uint16_t port = app.boundPort();
    try {
        const std::string healthWire = sendRawTcp(
            port,
            "GET /api/v1/health HTTP/1.1\r\nHost: 127.0.0.1\r\nOrigin: http://localhost:8080\r\n\r\n");
        expect(contains(healthWire, "HTTP/1.1 200 OK"), "Live GET /api/v1/health returns 200 OK");
        expect(contains(healthWire, "Access-Control-Allow-Origin: http://localhost:8080"),
               "Live allowed origin echoes ACAO");
        expect(contains(healthWire, "X-Content-Type-Options: nosniff"),
               "Live response includes nosniff header");

        const std::string badOriginWire = sendRawTcp(
            port,
            "GET /api/v1/health HTTP/1.1\r\nHost: 127.0.0.1\r\nOrigin: https://evil.example\r\n\r\n");
        expect(contains(badOriginWire, "HTTP/1.1 403 Forbidden"), "Live disallowed origin returns 403");
        expect(!contains(badOriginWire, "Access-Control-Allow-Origin"),
               "Live disallowed origin omits ACAO");

        const std::string badHeadWire = sendRawTcp(port, "INVALID\r\n\r\n");
        expect(contains(badHeadWire, "HTTP/1.1 400 Bad Request"), "Live malformed request line returns 400");

        const std::string bigClWire = sendRawTcp(
            port,
            "POST /api/v1/projects HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/json\r\nContent-Length: 99999\r\n\r\n");
        expect(contains(bigClWire, "HTTP/1.1 413 Payload Too Large"), "Live oversized Content-Length returns 413");
    } catch (const std::exception& ex) {
        std::cerr << "FAIL: Loopback socket exception: " << ex.what() << '\n';
        ++gTestsRun;
        ++gTestsFailed;
    }

    app.stop();
}

}  // namespace

int main() {
    testConfigRejectsWildcard();
    pixelforge::Application app(makeTestConfig());
    testHealthAndEnvelope(app);
    testCorsPolicies(app);
    testValidationAndRouting(app);
    testRequestHeadParser();
    testLiveLoopbackServer();

    std::cout << "M04 tests: " << (gTestsRun - gTestsFailed) << "/" << gTestsRun << " passed\n";
    return gTestsFailed == 0 ? 0 : 1;
}
