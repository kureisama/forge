#pragma once

#include <string>
#include <unordered_map>

namespace forge {

class ForgeHttpResponse {
public:
    ForgeHttpResponse();

    // ── Builder methods (return *this for chaining) ──

    // Set the status code and reason phrase
    ForgeHttpResponse& status(int code);

    // Set a header
    ForgeHttpResponse& header(const std::string& name, const std::string& value);

    // Set the body as a plain string
    ForgeHttpResponse& body(const std::string& content);

    // Set the body as JSON (auto-sets Content-Type header)
    ForgeHttpResponse& json(const std::string& json_content);

    // Set Content-Type header
    ForgeHttpResponse& content_type(const std::string& type);

    // ── Output ──

    // Build the complete HTTP response string ready to send over the wire
    std::string build() const;

    // ── Static factory methods for common responses ──

    static ForgeHttpResponse ok();
    static ForgeHttpResponse not_found();
    static ForgeHttpResponse bad_request();
    static ForgeHttpResponse internal_error();
    static ForgeHttpResponse method_not_allowed();

private:
    // Get the standard reason phrase for a status code
    static const char* reason_phrase(int code);

    int m_status_code;
    std::unordered_map<std::string, std::string> m_headers;
    std::string m_body;
};

} // namespace forge