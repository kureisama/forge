#include <forge/net/http_request.h>
#include <forge/core/logger.h>
#include <sstream>
#include <algorithm>

namespace forge {

// ══════════════════════════════════════════════════════════
// Main parser
// ══════════════════════════════════════════════════════════

bool ForgeHttpRequest::parse(const std::string& raw_data)
{
    // HTTP requests have two sections separated by a blank line (\r\n\r\n):
    //   1. Headers section (request line + headers)
    //   2. Body (everything after the blank line)

    size_t header_end = raw_data.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        FORGE_LOG_WARN("HTTP", "Malformed request — no header terminator found");
        return false;
    }

    std::string header_section = raw_data.substr(0, header_end);
    m_body = raw_data.substr(header_end + 4);  // Skip past \r\n\r\n

    // Split header section into lines
    std::istringstream stream(header_section);
    std::string line;
    bool first_line = true;

    while (std::getline(stream, line)) {
        // Remove trailing \r (getline strips \n but not \r)
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            continue;
        }

        if (first_line) {
            if (!parse_request_line(line)) {
                return false;
            }
            first_line = false;
        } else {
            if (!parse_header_line(line)) {
                return false;
            }
        }
    }

    if (first_line) {
        FORGE_LOG_WARN("HTTP", "Malformed request — no request line found");
        return false;
    }

    return true;
}

// ══════════════════════════════════════════════════════════
// Request line: "GET /path?key=val HTTP/1.1"
// ══════════════════════════════════════════════════════════

bool ForgeHttpRequest::parse_request_line(const std::string& line)
{
    // Split by spaces — expect exactly 3 parts
    std::istringstream stream(line);
    std::string method_str, path_str, version_str;

    if (!(stream >> method_str >> path_str >> version_str)) {
        FORGE_LOG_WARN("HTTP", "Malformed request line: " + line);
        return false;
    }

    m_method_string = method_str;
    m_method = string_to_method(method_str);
    m_path = path_str;
    m_version = version_str;

    // Split path from query string at '?'
    size_t query_pos = path_str.find('?');
    if (query_pos != std::string::npos) {
        m_clean_path = path_str.substr(0, query_pos);
        parse_query_string(path_str.substr(query_pos + 1));
    } else {
        m_clean_path = path_str;
    }

    return true;
}

// ══════════════════════════════════════════════════════════
// Header line: "Content-Type: application/json"
// ══════════════════════════════════════════════════════════

bool ForgeHttpRequest::parse_header_line(const std::string& line)
{
    // Find the colon separator
    size_t colon = line.find(':');
    if (colon == std::string::npos) {
        FORGE_LOG_WARN("HTTP", "Malformed header line: " + line);
        return false;
    }

    std::string name = line.substr(0, colon);
    std::string value = line.substr(colon + 1);

    // Trim leading whitespace from value
    size_t start = value.find_first_not_of(' ');
    if (start != std::string::npos) {
        value = value.substr(start);
    }

    // Store with lowercase key for case-insensitive lookup
    m_headers[to_lower(name)] = value;
    return true;
}

// ══════════════════════════════════════════════════════════
// Query string: "key1=val1&key2=val2"
// ══════════════════════════════════════════════════════════

void ForgeHttpRequest::parse_query_string(const std::string& query)
{
    std::istringstream stream(query);
    std::string pair;

    // Split by '&'
    while (std::getline(stream, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key = pair.substr(0, eq);
            std::string value = pair.substr(eq + 1);
            m_query_params[key] = value;
        } else {
            // Key with no value: "?flag&other=val"
            m_query_params[pair] = "";
        }
    }
}

// ══════════════════════════════════════════════════════════
// Accessors
// ══════════════════════════════════════════════════════════

HttpMethod ForgeHttpRequest::method() const { return m_method; }
const std::string& ForgeHttpRequest::method_string() const { return m_method_string; }
const std::string& ForgeHttpRequest::path() const { return m_path; }
const std::string& ForgeHttpRequest::clean_path() const { return m_clean_path; }
const std::string& ForgeHttpRequest::version() const { return m_version; }
const std::string& ForgeHttpRequest::body() const { return m_body; }

std::string ForgeHttpRequest::header(const std::string& name) const
{
    auto it = m_headers.find(to_lower(name));
    if (it != m_headers.end()) {
        return it->second;
    }
    return "";
}

bool ForgeHttpRequest::has_header(const std::string& name) const
{
    return m_headers.find(to_lower(name)) != m_headers.end();
}

const std::unordered_map<std::string, std::string>& ForgeHttpRequest::headers() const
{
    return m_headers;
}

std::string ForgeHttpRequest::query_param(const std::string& name) const
{
    auto it = m_query_params.find(name);
    if (it != m_query_params.end()) {
        return it->second;
    }
    return "";
}

bool ForgeHttpRequest::has_query_param(const std::string& name) const
{
    return m_query_params.find(name) != m_query_params.end();
}

const std::unordered_map<std::string, std::string>& ForgeHttpRequest::query_params() const
{
    return m_query_params;
}

size_t ForgeHttpRequest::content_length() const
{
    std::string val = header("content-length");
    if (val.empty()) {
        return 0;
    }

    try {
        return std::stoull(val);
    } catch (...) {
        return 0;
    }
}

// ══════════════════════════════════════════════════════════
// Helpers
// ══════════════════════════════════════════════════════════

HttpMethod ForgeHttpRequest::string_to_method(const std::string& method)
{
    if (method == "GET")     return HttpMethod::GET;
    if (method == "POST")    return HttpMethod::POST;
    if (method == "PUT")     return HttpMethod::PUT;
    if (method == "DELETE")  return HttpMethod::DELETE_;
    if (method == "PATCH")   return HttpMethod::PATCH;
    if (method == "HEAD")    return HttpMethod::HEAD;
    if (method == "OPTIONS") return HttpMethod::OPTIONS;
    return HttpMethod::UNKNOWN;
}

std::string ForgeHttpRequest::to_lower(const std::string& str)
{
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return result;
}

} // namespace forge