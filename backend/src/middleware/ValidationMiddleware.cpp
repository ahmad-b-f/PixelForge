#include "middleware/ValidationMiddleware.hpp"

#include <cctype>

#include "core/Constants.hpp"

namespace pixelforge {
namespace {

bool isAllowedMethod(const std::string& method) {
    return method == "GET" || method == "POST" || method == "PUT" ||
           method == "PATCH" || method == "DELETE" || method == "OPTIONS";
}

bool isJsonContentType(const std::string& headerValue) {
    const std::string lower = asciiLower(headerValue);
    const std::size_t semi = lower.find(';');
    std::string media = (semi == std::string::npos) ? lower : lower.substr(0, semi);
    while (!media.empty() && std::isspace(static_cast<unsigned char>(media.front()))) {
        media.erase(media.begin());
    }
    while (!media.empty() && std::isspace(static_cast<unsigned char>(media.back()))) {
        media.pop_back();
    }
    return media == "application/json";
}

class JsonSyntaxParser {
public:
    explicit JsonSyntaxParser(const std::string& text)
        : text_(text) {}

    bool parseObjectRoot(std::string& errorOut) {
        skipWhitespace();
        if (peek() != '{') {
            errorOut = "Request body must be a JSON object.";
            return false;
        }
        if (!parseObject(0, errorOut)) {
            return false;
        }
        skipWhitespace();
        if (pos_ != text_.size()) {
            errorOut = "Unexpected trailing content after JSON object.";
            return false;
        }
        return true;
    }

private:
    char peek() const {
        return pos_ < text_.size() ? text_[pos_] : '\0';
    }

    void skipWhitespace() {
        while (pos_ < text_.size()) {
            const char ch = text_[pos_];
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    bool parseValue(int depth, std::string& errorOut) {
        if (depth > constants::kMaxJsonNestingDepth) {
            errorOut = "JSON nesting depth exceeds limit.";
            return false;
        }
        skipWhitespace();
        const char ch = peek();
        if (ch == '{') return parseObject(depth, errorOut);
        if (ch == '[') return parseArray(depth, errorOut);
        if (ch == '"') return parseString(errorOut);
        if (ch == 't') return matchLiteral("true", errorOut);
        if (ch == 'f') return matchLiteral("false", errorOut);
        if (ch == 'n') return matchLiteral("null", errorOut);
        if (ch == '-' || (ch >= '0' && ch <= '9')) return parseNumber(errorOut);
        errorOut = "Malformed JSON value.";
        return false;
    }

    bool parseObject(int depth, std::string& errorOut) {
        if (depth >= constants::kMaxJsonNestingDepth) {
            errorOut = "JSON nesting depth exceeds limit.";
            return false;
        }
        ++pos_;  // consume '{'
        skipWhitespace();
        if (peek() == '}') {
            ++pos_;
            return true;
        }
        while (true) {
            skipWhitespace();
            if (peek() != '"') {
                errorOut = "Expected string key in JSON object.";
                return false;
            }
            if (!parseString(errorOut)) {
                return false;
            }
            skipWhitespace();
            if (peek() != ':') {
                errorOut = "Expected ':' after JSON object key.";
                return false;
            }
            ++pos_;
            if (!parseValue(depth + 1, errorOut)) {
                return false;
            }
            skipWhitespace();
            const char next = peek();
            if (next == ',') {
                ++pos_;
                continue;
            }
            if (next == '}') {
                ++pos_;
                return true;
            }
            errorOut = "Expected ',' or '}' in JSON object.";
            return false;
        }
    }

    bool parseArray(int depth, std::string& errorOut) {
        if (depth >= constants::kMaxJsonNestingDepth) {
            errorOut = "JSON nesting depth exceeds limit.";
            return false;
        }
        ++pos_;  // consume '['
        skipWhitespace();
        if (peek() == ']') {
            ++pos_;
            return true;
        }
        while (true) {
            if (!parseValue(depth + 1, errorOut)) {
                return false;
            }
            skipWhitespace();
            const char next = peek();
            if (next == ',') {
                ++pos_;
                continue;
            }
            if (next == ']') {
                ++pos_;
                return true;
            }
            errorOut = "Expected ',' or ']' in JSON array.";
            return false;
        }
    }

    bool parseString(std::string& errorOut) {
        ++pos_;  // consume '"'
        while (pos_ < text_.size()) {
            const unsigned char ch = static_cast<unsigned char>(text_[pos_++]);
            if (ch == '"') {
                return true;
            }
            if (ch < 0x20) {
                errorOut = "Unescaped control character in JSON string.";
                return false;
            }
            if (ch == '\\') {
                if (pos_ >= text_.size()) {
                    errorOut = "Unterminated escape sequence in JSON string.";
                    return false;
                }
                const char esc = text_[pos_++];
                switch (esc) {
                    case '"':
                    case '\\':
                    case '/':
                    case 'b':
                    case 'f':
                    case 'n':
                    case 'r':
                    case 't':
                        break;
                    case 'u':
                        for (int i = 0; i < 4; ++i) {
                            if (pos_ >= text_.size() || !std::isxdigit(static_cast<unsigned char>(text_[pos_++]))) {
                                errorOut = "Invalid unicode escape in JSON string.";
                                return false;
                            }
                        }
                        break;
                    default:
                        errorOut = "Invalid escape sequence in JSON string.";
                        return false;
                }
            }
        }
        errorOut = "Unterminated JSON string.";
        return false;
    }

    bool parseNumber(std::string& errorOut) {
        if (peek() == '-') {
            ++pos_;
        }
        if (pos_ >= text_.size()) {
            errorOut = "Incomplete JSON number.";
            return false;
        }
        if (text_[pos_] == '0') {
            ++pos_;
        } else if (text_[pos_] >= '1' && text_[pos_] <= '9') {
            while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') {
                ++pos_;
            }
        } else {
            errorOut = "Invalid JSON number.";
            return false;
        }
        if (peek() == '.') {
            ++pos_;
            if (pos_ >= text_.size() || text_[pos_] < '0' || text_[pos_] > '9') {
                errorOut = "Invalid fraction in JSON number.";
                return false;
            }
            while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') {
                ++pos_;
            }
        }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') {
                ++pos_;
            }
            if (pos_ >= text_.size() || text_[pos_] < '0' || text_[pos_] > '9') {
                errorOut = "Invalid exponent in JSON number.";
                return false;
            }
            while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') {
                ++pos_;
            }
        }
        return true;
    }

    bool matchLiteral(const char* literal, std::string& errorOut) {
        for (const char* p = literal; *p != '\0'; ++p) {
            if (pos_ >= text_.size() || text_[pos_] != *p) {
                errorOut = "Malformed JSON literal.";
                return false;
            }
            ++pos_;
        }
        return true;
    }

    const std::string& text_;
    std::size_t pos_ = 0;
};

}  // namespace

ValidationMiddleware::ValidationMiddleware(std::size_t maxBodyBytes)
    : maxBodyBytes_(maxBodyBytes) {}

bool ValidationMiddleware::isValidJsonObject(const std::string& input, std::string& errorMessage) {
    JsonSyntaxParser parser(input);
    return parser.parseObjectRoot(errorMessage);
}

bool ValidationMiddleware::hasPathTraversal(const std::string& path) {
    if (path.find('\0') != std::string::npos || path.find('\\') != std::string::npos) {
        return true;
    }
    const std::string lower = asciiLower(path);
    if (lower.find("%2e") != std::string::npos || lower.find("%2f") != std::string::npos ||
        lower.find("%5c") != std::string::npos) {
        return true;
    }
    std::size_t start = 0;
    while (start <= path.size()) {
        const std::size_t slash = path.find('/', start);
        const std::string seg = (slash == std::string::npos)
            ? path.substr(start)
            : path.substr(start, slash - start);
        if (seg == "..") {
            return true;
        }
        if (slash == std::string::npos) {
            break;
        }
        start = slash + 1;
    }
    return false;
}

std::optional<ApiError> ValidationMiddleware::validate(const HttpRequest& request) const {
    if (!isAllowedMethod(request.method)) {
        return ApiError{400, ErrorCode::BadRequest, "Unsupported HTTP method.", std::nullopt, std::nullopt};
    }

    if (request.rawTarget.empty() || request.rawTarget.front() != '/' ||
        request.rawTarget.size() > constants::kMaxRequestTargetBytes) {
        return ApiError{400, ErrorCode::BadRequest, "Invalid request target.", std::nullopt, std::nullopt};
    }

    if (hasPathTraversal(request.path)) {
        return ApiError{400, ErrorCode::BadRequest, "Invalid path segment in request target.", std::nullopt, std::nullopt};
    }

    if (request.body.size() > maxBodyBytes_) {
        return ApiError{413, ErrorCode::PayloadTooLarge, "Request body exceeds configured maximum size.", std::nullopt, std::nullopt};
    }

    if (request.method == "POST" || request.method == "PUT" || request.method == "PATCH") {
        const auto contentType = request.header("content-type");
        if (!contentType.has_value() || !isJsonContentType(*contentType)) {
            return ApiError{400, ErrorCode::BadRequest, "Content-Type must be application/json.", std::nullopt, std::nullopt};
        }
        std::string jsonError;
        if (!isValidJsonObject(request.body, jsonError)) {
            return ApiError{400, ErrorCode::BadRequest, jsonError, std::nullopt, std::nullopt};
        }
    }

    return std::nullopt;
}

}  // namespace pixelforge
