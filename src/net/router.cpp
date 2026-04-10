#include <forge/net/router.h>
#include <forge/core/logger.h>

namespace forge {

// ══════════════════════════════════════════════════════════
// Route registration
// ══════════════════════════════════════════════════════════

void ForgeRouter::get(const std::string& path, RouteHandler handler)
{
    route(HttpMethod::GET, path, std::move(handler));
}

void ForgeRouter::post(const std::string& path, RouteHandler handler)
{
    route(HttpMethod::POST, path, std::move(handler));
}

void ForgeRouter::put(const std::string& path, RouteHandler handler)
{
    route(HttpMethod::PUT, path, std::move(handler));
}

void ForgeRouter::del(const std::string& path, RouteHandler handler)
{
    route(HttpMethod::DELETE_, path, std::move(handler));
}

void ForgeRouter::patch(const std::string& path, RouteHandler handler)
{
    route(HttpMethod::PATCH, path, std::move(handler));
}

void ForgeRouter::route(HttpMethod method, const std::string& path, RouteHandler handler)
{
    Route r;
    r.method = method;
    r.path = path;
    r.handler = std::move(handler);
    r.segments = split_path(path);

    // Mark which segments are parameters
    for (const auto& seg : r.segments) {
        r.is_param.push_back(!seg.empty() && seg[0] == ':');
    }

    FORGE_LOG_DEBUG("Router", "Registered route: " + path);
    m_routes.push_back(std::move(r));
}

// ══════════════════════════════════════════════════════════
// Middleware
// ══════════════════════════════════════════════════════════

void ForgeRouter::use(Middleware middleware)
{
    m_middleware.push_back(std::move(middleware));
    FORGE_LOG_DEBUG("Router", "Middleware added (total: " + std::to_string(m_middleware.size()) + ")");
}

// ══════════════════════════════════════════════════════════
// Route resolution
// ══════════════════════════════════════════════════════════

ForgeHttpResponse ForgeRouter::handle(const ForgeHttpRequest& request)
{
    // Find matching route
    std::unordered_map<std::string, std::string> params;
    RouteHandler matched_handler = nullptr;

    for (const auto& route : m_routes) {
        // Check method first (fast rejection)
        if (route.method != request.method()) {
            continue;
        }

        // Try to match the path
        if (match_route(route, request.clean_path(), params)) {
            matched_handler = route.handler;
            break;
        }
    }

    // No route found
    if (!matched_handler) {
        FORGE_LOG_WARN("Router", "No route for " + request.method_string() + " " + request.clean_path());
        return ForgeHttpResponse::not_found();
    }

    // Build the final handler by wrapping with middleware (inside-out).
    // Middleware[0] is the outermost, Middleware[last] is closest to the handler.
    RouteHandler final_handler = matched_handler;

    for (int i = static_cast<int>(m_middleware.size()) - 1; i >= 0; --i) {
        // Capture the current handler and middleware by value
        auto current_handler = final_handler;
        auto& mw = m_middleware[i];

        final_handler = [&mw, current_handler](const ForgeHttpRequest& req) -> ForgeHttpResponse {
            return mw(req, current_handler);
        };
    }

    // Execute the middleware chain → handler
    return final_handler(request);
}

size_t ForgeRouter::route_count() const
{
    return m_routes.size();
}

// ══════════════════════════════════════════════════════════
// Path matching
// ══════════════════════════════════════════════════════════

bool ForgeRouter::match_route(const Route& route, const std::string& request_path,
                               std::unordered_map<std::string, std::string>& params) const
{
    auto request_segments = split_path(request_path);

    // Different number of segments = no match
    if (request_segments.size() != route.segments.size()) {
        return false;
    }

    // Compare segment by segment
    params.clear();
    for (size_t i = 0; i < route.segments.size(); ++i) {
        if (route.is_param[i]) {
            // Parameter segment — extract the value
            // ":id" in the route matches "42" in the request → params["id"] = "42"
            std::string param_name = route.segments[i].substr(1);  // Remove the ':'
            params[param_name] = request_segments[i];
        } else {
            // Literal segment — must match exactly
            if (route.segments[i] != request_segments[i]) {
                return false;
            }
        }
    }

    return true;
}

std::vector<std::string> ForgeRouter::split_path(const std::string& path)
{
    std::vector<std::string> segments;
    std::string segment;

    for (char c : path) {
        if (c == '/') {
            if (!segment.empty()) {
                segments.push_back(segment);
                segment.clear();
            }
        } else {
            segment += c;
        }
    }

    // Don't forget the last segment
    if (!segment.empty()) {
        segments.push_back(segment);
    }

    return segments;
}

} // namespace forge