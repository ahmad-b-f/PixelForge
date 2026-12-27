#pragma once

#include <string>
#include <utility>
#include <vector>

#include "core/Errors.hpp"

namespace pixelforge {

inline const char* statusReason(int code) {
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 202: return "Accepted";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 413: return "Payload Too Large";
        case 422: return "Unprocessable Entity";
        case 423: return "Locked";
        case 429: return "Too Many Requests";
        case 500: return "Internal Server Error";
        case 503: return "Service Unavailable";
        default: return "OK";
    }
}

struct HttpResponse {
    int statusCode = 200;
    std::string reason = "OK";
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;

    void setHeader(const std::string& name, const std::string& value) {
        for (auto& kv : headers) {
            if (kv.first == name) {
                kv.second = value;
                return;
            }
        }
        headers.emplace_back(name, value);
    }

    static HttpResponse okJson(const std::string& rawJsonData, int status = 200) {
        HttpResponse response;
        response.statusCode = status;
        response.reason = statusReason(status);
        response.setHeader("Content-Type", "application/json; charset=utf-8");
        response.body = formatSuccessJson(rawJsonData);
        return response;
    }

    static HttpResponse noContent() {
        HttpResponse response;
        response.statusCode = 204;
        response.reason = statusReason(204);
        return response;
    }

    static HttpResponse fromError(const ApiError& error) {
        HttpResponse response;
        response.statusCode = error.httpStatus;
        response.reason = statusReason(error.httpStatus);
        response.setHeader("Content-Type", "application/json; charset=utf-8");
        if (error.retryAfterSeconds.has_value()) {
            response.setHeader("Retry-After", std::to_string(*error.retryAfterSeconds));
        }
        response.body = formatErrorJson(error);
        return response;
    }
};

}  // namespace pixelforge
