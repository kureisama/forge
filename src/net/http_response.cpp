#include <forge/net/http_response.h>

namespace forge {

// ── Constructor ──
ForgeHttpResponse::ForgeHttpResponse()
    : m_status_code(200)
{
    // Default headers every response should have
    m_headers["Server"] = "Forge/0.1.0";
    m_headers["Connection"] = "close";
}

// ══════════════════════════════════════════════════════════
// Builder methods
// ══════════════════════════════════════════════════════════

ForgeHttpResponse& ForgeHttpResponse::status(int code)
{
    m_status_code = code;
    return *this;
}

ForgeHttpResponse& ForgeHttpResponse::header(const std::string& name, const std::string& value)
{
    m_headers[name] = value;
    return *this;
}

ForgeHttpResponse& ForgeHttpResponse::body(const std::string& content)
{
    m_body = content;
    m_headers["Content-Length"] = std::to_string(content.size());
    return *this;
}

ForgeHttpResponse& ForgeHttpResponse::json(const std::string& json_content)
{
    m_headers["Content-Type"] = "application/json";
    return body(json_content);
}

ForgeHttpResponse& ForgeHttpResponse::content_type(const std::string& type)
{
    m_headers["Content-Type"] = type;
    return *this;
}

// ══════════════════════════════════════════════════════════
// Build the raw HTTP response
// ══════════════════════════════════════════════════════════

std::string ForgeHttpResponse::build() const
{
    std::string response;

    // Status line: "HTTP/1.1 200 OK\r\n"
    response += "HTTP/1.1 " + std::to_string(m_status_code) + " " + reason_phrase(m_status_code) + "\r\n";

    // Headers
    for (const auto& [name, value] : m_headers) {
        response += name + ": " + value + "\r\n";
    }

    // Blank line separating headers from body
    response += "\r\n";

    // Body
    response += m_body;

    return response;
}

// ══════════════════════════════════════════════════════════
// Factory methods
// ══════════════════════════════════════════════════════════

ForgeHttpResponse ForgeHttpResponse::ok()
{
    return ForgeHttpResponse().status(200);
}

ForgeHttpResponse ForgeHttpResponse::not_found()
{
    return ForgeHttpResponse()
        .status(404)
        .json("{\"error\": \"Not Found\"}");
}

ForgeHttpResponse ForgeHttpResponse::bad_request()
{
    return ForgeHttpResponse()
        .status(400)
        .json("{\"error\": \"Bad Request\"}");
}

ForgeHttpResponse ForgeHttpResponse::internal_error()
{
    return ForgeHttpResponse()
        .status(500)
        .json("{\"error\": \"Internal Server Error\"}");
}

ForgeHttpResponse ForgeHttpResponse::method_not_allowed()
{
    return ForgeHttpResponse()
        .status(405)
        .json("{\"error\": \"Method Not Allowed\"}");
}

// ══════════════════════════════════════════════════════════
// Reason phrases (HTTP/1.1 standard)
// ══════════════════════════════════════════════════════════

const char* ForgeHttpResponse::reason_phrase(int code)
{
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 304: return "Not Modified";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 408: return "Request Timeout";
        case 409: return "Conflict";
        case 413: return "Payload Too Large";
        case 415: return "Unsupported Media Type";
        case 429: return "Too Many Requests";
        case 500: return "Internal Server Error";
        case 502: return "Bad Gateway";
        case 503: return "Service Unavailable";
        default:  return "Unknown";
    }
}

} // namespace forge