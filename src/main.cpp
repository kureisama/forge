#include <iostream>
#include <cstdlib>
#include <forge/core/version.h>
#include <forge/core/logger.h>
#include <forge/core/event_bus.h>
#include <forge/runtime/thread_pool.h>
#include <forge/net/http_server.h>

int main(int argc, char* argv[])
{
    auto& logger = forge::ForgeLogger::instance();
    auto& bus = forge::ForgeEventBus::instance();

    FORGE_LOG_INFO("Forge", "=================================");
    FORGE_LOG_INFO("Forge", "  FORGE v" FORGE_VERSION_STRING);
    FORGE_LOG_INFO("Forge", "  Real-Time AI Application Framework");
    FORGE_LOG_INFO("Forge", "=================================");

#if defined(FORGE_PLATFORM_WINDOWS)
    FORGE_LOG_INFO("Platform", "Windows");
#elif defined(FORGE_PLATFORM_LINUX)
    FORGE_LOG_INFO("Platform", "Linux");
#elif defined(FORGE_PLATFORM_MACOS)
    FORGE_LOG_INFO("Platform", "macOS");
#endif

    // ── Create the HTTP server ──
    forge::ForgeHttpServer server;
    server.set_address("0.0.0.0", 9090);

    // ── Register routes ──

    // Health check endpoint
    server.router().get("/api/system/health", [](const forge::ForgeHttpRequest& req) {
        return forge::ForgeHttpResponse::ok()
            .json("{\"status\": \"healthy\", \"version\": \"" FORGE_VERSION_STRING "\"}");
    });

    // System info endpoint
    server.router().get("/api/system/info", [](const forge::ForgeHttpRequest& req) {
        std::string json = "{";
        json += "\"name\": \"Forge\",";
        json += "\"version\": \"" FORGE_VERSION_STRING "\",";
#if defined(FORGE_PLATFORM_WINDOWS)
        json += "\"platform\": \"Windows\",";
#elif defined(FORGE_PLATFORM_LINUX)
        json += "\"platform\": \"Linux\",";
#elif defined(FORGE_PLATFORM_MACOS)
        json += "\"platform\": \"macOS\",";
#endif
        json += "\"modules\": [\"core\", \"runtime\", \"net\"]";
        json += "}";

        return forge::ForgeHttpResponse::ok().json(json);
    });

    // Echo endpoint — returns whatever you POST to it
    server.router().post("/api/echo", [](const forge::ForgeHttpRequest& req) {
        return forge::ForgeHttpResponse::ok()
            .json("{\"echo\": \"" + req.body() + "\"}");
    });

    // Greeting with path parameter
    server.router().get("/api/greet/:name", [](const forge::ForgeHttpRequest& req) {
        // For now, extract the name from the path manually
        // (we'll improve this when we wire path params through the request)
        std::string path = req.clean_path();
        std::string name = path.substr(path.rfind('/') + 1);

        return forge::ForgeHttpResponse::ok()
            .json("{\"message\": \"Hello, " + name + "! Welcome to Forge.\"}");
    });

    // Root — simple welcome page
    server.router().get("/", [](const forge::ForgeHttpRequest& req) {
        std::string html = "<!DOCTYPE html><html><head>";
        html += "<title>Forge</title>";
        html += "<style>";
        html += "body { font-family: Arial, sans-serif; background: #0f172a; color: #e2e8f0; ";
        html += "display: flex; justify-content: center; align-items: center; height: 100vh; margin: 0; }";
        html += ".container { text-align: center; }";
        html += "h1 { font-size: 4em; color: #3b82f6; margin-bottom: 0.2em; }";
        html += "p { font-size: 1.2em; color: #94a3b8; }";
        html += "a { color: #3b82f6; text-decoration: none; }";
        html += "a:hover { text-decoration: underline; }";
        html += ".endpoints { margin-top: 2em; text-align: left; display: inline-block; }";
        html += ".endpoints code { background: #1e293b; padding: 4px 8px; border-radius: 4px; color: #38bdf8; }";
        html += "</style></head><body>";
        html += "<div class='container'>";
        html += "<h1>FORGE</h1>";
        html += "<p>Real-Time AI Application Framework</p>";
        html += "<p>v" FORGE_VERSION_STRING " | Built from scratch in C++</p>";
        html += "<div class='endpoints'>";
        html += "<p><code>GET</code> <a href='/api/system/health'>/api/system/health</a></p>";
        html += "<p><code>GET</code> <a href='/api/system/info'>/api/system/info</a></p>";
        html += "<p><code>GET</code> <a href='/api/greet/Kurei'>/api/greet/:name</a></p>";
        html += "</div></div></body></html>";

        return forge::ForgeHttpResponse::ok()
            .content_type("text/html")
            .body(html);
    });

    // ── Logging middleware ──
    server.router().use([](const forge::ForgeHttpRequest& req, const forge::RouteHandler& next) {
        auto start = std::chrono::high_resolution_clock::now();

        // Call the actual handler
        auto response = next(req);

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

        FORGE_LOG_INFO("HTTP", req.method_string() + " " + req.clean_path()
            + " — " + std::to_string(duration.count()) + "us");

        return response;
    });

    FORGE_LOG_INFO("Forge", "Routes registered: " + std::to_string(server.router().route_count()));
    FORGE_LOG_INFO("Forge", "Starting server...");
    FORGE_LOG_INFO("Forge", "Press Ctrl+C to stop");

    // Start the server (blocking — runs until Ctrl+C)
    server.start();

    return EXIT_SUCCESS;
}