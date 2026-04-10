#pragma once

#include <string>
#include <unordered_map>

namespace forge {

// ── HTTP Methods ──
enum class HttpMethod {
    GET,
    POST,
    PUT,
    DELETE_,   // DELETE is a C++ keyword on some compilers
    PATCH,
    HEAD,
    OPTIONS,
    UNKNOWN
};

class ForgeHttpRequest {
public:
    ForgeHttpRequest() = default;

    // Parse a raw HTTP request string into this object.
    // Returns true if parsing succeeded.
    bool parse(const std::string& raw_data);

    // ── Accessors ──
    HttpMethod method() const;
    const std::string& method_string() const;
    const std::string& path() const;
    const std::string& version() const;
    const std::string& body() const;

    // Get a specific header (case-insensitive lookup)
    std::string header(const std::string& name) const;

    // Check if a header exists
    bool has_header(const std::string& name) const;

    // Get all headers
    const std::unordered_map<std::string, std::string>& headers() const;

    // Get a specific query parameter
    std::string query_param(const std::string& name) const;

    // Check if a query parameter exists
    bool has_query_param(const std::string& name) const;

    // Get all query parameters
    const std::unordered_map<std::string, std::string>& query_params() const;

    // Get the path without query string
    const std::string& clean_path() const;

    // Content length from headers (0 if not present)
    size_t content_length() const;

private:
    // Parse the request line: "GET /path?key=val HTTP/1.1"
    bool parse_request_line(const std::string& line);

    // Parse a single header line: "Content-Type: application/json"
    bool parse_header_line(const std::string& line);

    // Parse query string from the URL: "key1=val1&key2=val2"
    void parse_query_string(const std::string& query);

    // Convert a method string to the enum
    static HttpMethod string_to_method(const std::string& method);

    // Convert a string to lowercase (for case-insensitive header lookup)
    static std::string to_lower(const std::string& str);

    HttpMethod m_method = HttpMethod::UNKNOWN;
    std::string m_method_string;
    std::string m_path;         // Full path including query string
    std::string m_clean_path;   // Path without query string
    std::string m_version;
    std::string m_body;

    // Headers stored with lowercase keys for case-insensitive lookup
    std::unordered_map<std::string, std::string> m_headers;

    // Query parameters parsed from the URL
    std::unordered_map<std::string, std::string> m_query_params;
};

} // namespace forge