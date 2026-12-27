#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace pixelforge {

enum class ErrorCode {
    BadRequest,
    Unauthorized,
    SessionExpired,
    Forbidden,
    AccessRevoked,
    NotFound,
    Conflict,
    RevisionConflict,
    OperationIdConflict,
    PayloadTooLarge,
    UnprocessableEntity,
    ApplicationLocked,
    QuotaExceeded,
    QueueSaturated,
    InternalError
};

inline const char* errorCodeToString(ErrorCode code) {
    switch (code) {
        case ErrorCode::BadRequest: return "BAD_REQUEST";
        case ErrorCode::Unauthorized: return "UNAUTHORIZED";
        case ErrorCode::SessionExpired: return "SESSION_EXPIRED";
        case ErrorCode::Forbidden: return "FORBIDDEN";
        case ErrorCode::AccessRevoked: return "ACCESS_REVOKED";
        case ErrorCode::NotFound: return "NOT_FOUND";
        case ErrorCode::Conflict: return "CONFLICT";
        case ErrorCode::RevisionConflict: return "REVISION_CONFLICT";
        case ErrorCode::OperationIdConflict: return "OPERATION_ID_CONFLICT";
        case ErrorCode::PayloadTooLarge: return "PAYLOAD_TOO_LARGE";
        case ErrorCode::UnprocessableEntity: return "UNPROCESSABLE_ENTITY";
        case ErrorCode::ApplicationLocked: return "APPLICATION_LOCKED";
        case ErrorCode::QuotaExceeded: return "QUOTA_EXCEEDED";
        case ErrorCode::QueueSaturated: return "QUEUE_SATURATED";
        case ErrorCode::InternalError: return "INTERNAL_ERROR";
    }
    return "INTERNAL_ERROR";
}

struct ApiError {
    int httpStatus = 500;
    ErrorCode code = ErrorCode::InternalError;
    std::string message;
    std::optional<std::uint64_t> currentRevision;
    std::optional<int> retryAfterSeconds;
};

inline std::string jsonEscape(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (unsigned char ch : input) {
        switch (ch) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (ch < 0x20) {
                    static constexpr char kHex[] = "0123456789abcdef";
                    out += "\\u00";
                    out.push_back(kHex[(ch >> 4) & 0x0f]);
                    out.push_back(kHex[ch & 0x0f]);
                } else {
                    out.push_back(static_cast<char>(ch));
                }
                break;
        }
    }
    return out;
}

inline std::string formatErrorJson(const ApiError& error) {
    std::string body = "{\"success\":false,\"data\":null,\"error\":{\"code\":\"";
    body += errorCodeToString(error.code);
    body += "\",\"message\":\"";
    body += jsonEscape(error.message);
    body += "\"";
    if (error.currentRevision.has_value()) {
        body += ",\"currentRevision\":";
        body += std::to_string(*error.currentRevision);
    }
    if (error.retryAfterSeconds.has_value()) {
        body += ",\"retryAfterSeconds\":";
        body += std::to_string(*error.retryAfterSeconds);
    }
    body += "}}";
    return body;
}

inline std::string formatSuccessJson(const std::string& rawJsonData) {
    std::string body = "{\"success\":true,\"data\":";
    body += rawJsonData;
    body += ",\"error\":null}";
    return body;
}

}  // namespace pixelforge
