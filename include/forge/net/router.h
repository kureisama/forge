#pragma once

#include <string>
#include <functional>
#include <unordered_map>
#include <vector>
#include <forge/net/http_request.h>
#include <forge/net/http_response.h>

namespace forge {

// ── Route handler type ──
// Every route handler takes a request and returns a response.
using RouteHandler = std::function<ForgeHttpResponse(const ForgeHttpRequest&)>;

// ── Middleware type ──
// Middleware wraps a handler: it receives the request AND the next handler,
// can modify the request/response, or short-circuit entirely.
using Middleware = std::function<ForgeHttpResponse(const ForgeHttpRequest&, const RouteHandler&)>;

class ForgeRouter {
public:
    ForgeRouter() = default;

    // ── Route registration ──

    // Register a handler for a specific method + path
    void get(const std::string& path, RouteHandler handler);
    void post(const std::string& path, RouteHandler handler);
    void put(const std::string& path, RouteHandler handler);
    void del(const std::string& path, RouteHandler handler);
    void patch(const std::string& path, RouteHandler handler);

    // Register for any method
    void route(HttpMethod method, const std::string& path, RouteHandler handler);

    // ── Middleware ──

    // Add global middleware (runs on every request)
    void use(Middleware middleware);

    // ── Route resolution ──

    // Find and execute the handler for a request.
    // Runs middleware chain, then the matched handler.
    // Returns 404 if no route matches.
    ForgeHttpResponse handle(const ForgeHttpRequest& request);

    // Check how many routes are registered
    size_t route_count() const;

private:
    // A single route entry
    struct Route {
        HttpMethod method;
        std::string path;
        RouteHandler handler;

        // Path segments for matching (split at '/')
        std::vector<std::string> segments;

        // Which segments are parameters (start with ':')
        std::vector<bool> is_param;
    };

    // Try to match a request path against a route pattern.
    // Extracts path parameters like :id into the params map.
    bool match_route(const Route& route, const std::string& request_path,
                     std::unordered_map<std::string, std::string>& params) const;

    // Split a path into segments: "/api/users/:id" → ["api", "users", ":id"]
    static std::vector<std::string> split_path(const std::string& path);

    std::vector<Route> m_routes;
    std::vector<Middleware> m_middleware;
};

} // namespace forge