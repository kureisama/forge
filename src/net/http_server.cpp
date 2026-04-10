#include <forge/net/http_server.h>
#include <forge/net/http_request.h>
#include <forge/net/http_response.h>
#include <forge/core/logger.h>

namespace forge {

// ══════════════════════════════════════════════════════════
// Lifecycle
// ══════════════════════════════════════════════════════════

ForgeHttpServer::ForgeHttpServer()
    : m_address("0.0.0.0")
    , m_port(8080)
{
}

ForgeHttpServer::~ForgeHttpServer()
{
    stop();
}

void ForgeHttpServer::set_address(const std::string& address, uint16_t port)
{
    m_address = address;
    m_port = port;
}

ForgeRouter& ForgeHttpServer::router()
{
    return m_router;
}

// ══════════════════════════════════════════════════════════
// Start / Stop
// ══════════════════════════════════════════════════════════

bool ForgeHttpServer::start()
{
    // Initialize Winsock (no-op on Linux)
    if (!ForgeSocket::initialize_system()) {
        return false;
    }

    // Create the server socket
    if (!m_server_socket.create()) {
        return false;
    }

    // Allow immediate restart without "address in use" error
    m_server_socket.set_reuse_address(true);

    // Bind to the configured address and port
    if (!m_server_socket.bind(m_address, m_port)) {
        return false;
    }

    // Start listening for connections
    if (!m_server_socket.listen()) {
        return false;
    }

    m_running = true;
    FORGE_LOG_INFO("HTTP", "Server listening on http://" + m_address + ":" + std::to_string(m_port));

    // Run the accept loop (blocks here until stop() is called)
    accept_loop();

    return true;
}

bool ForgeHttpServer::start_async()
{
    m_server_thread = std::thread([this]() {
        start();
    });

    // Give the server a moment to bind and start listening
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    return m_running;
}

void ForgeHttpServer::stop()
{
    if (!m_running) {
        return;
    }

    FORGE_LOG_INFO("HTTP", "Server shutting down...");
    m_running = false;

    // Close the server socket — this unblocks the accept() call
    m_server_socket.close();

    // Wait for the server thread to finish if running async
    if (m_server_thread.joinable()) {
        m_server_thread.join();
    }

    ForgeSocket::shutdown_system();
    FORGE_LOG_INFO("HTTP", "Server stopped");
}

bool ForgeHttpServer::is_running() const
{
    return m_running;
}

uint16_t ForgeHttpServer::port() const
{
    return m_port;
}

// ══════════════════════════════════════════════════════════
// Accept loop
// ══════════════════════════════════════════════════════════

void ForgeHttpServer::accept_loop()
{
    while (m_running) {
        // Block until a client connects (or socket is closed)
        ForgeSocket client = m_server_socket.accept();

        if (!client.is_valid()) {
            // accept() failed — either we're shutting down or a real error
            if (m_running) {
                FORGE_LOG_ERROR("HTTP", "Accept failed while server is running");
            }
            continue;
        }

        // Handle the client on the current thread (sequential for now)
        // Later we'll dispatch to the thread pool
        handle_client(std::move(client));
    }
}

// ══════════════════════════════════════════════════════════
// Client handling
// ══════════════════════════════════════════════════════════

void ForgeHttpServer::handle_client(ForgeSocket client)
{
    // Read the raw HTTP request
    std::string raw_request = read_request(client);

    if (raw_request.empty()) {
        // Client disconnected or sent nothing
        return;
    }

    // Parse the HTTP request
    ForgeHttpRequest request;
    ForgeHttpResponse response;

    if (!request.parse(raw_request)) {
        // Malformed request
        response = ForgeHttpResponse::bad_request();
    } else {
        FORGE_LOG_INFO("HTTP", request.method_string() + " " + request.clean_path());

        // Route the request to the appropriate handler
        response = m_router.handle(request);
    }

    // Add CORS headers for browser compatibility
    response.header("Access-Control-Allow-Origin", "*");
    response.header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, PATCH, OPTIONS");
    response.header("Access-Control-Allow-Headers", "Content-Type, Authorization");

    // Handle CORS preflight
    if (request.method() == HttpMethod::OPTIONS) {
        response = ForgeHttpResponse::ok()
            .header("Access-Control-Allow-Origin", "*")
            .header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, PATCH, OPTIONS")
            .header("Access-Control-Allow-Headers", "Content-Type, Authorization")
            .body("");
    }

    // Send the response
    std::string raw_response = response.build();
    client.send(raw_response);

    // Socket closes automatically when client goes out of scope (RAII)
}

// ══════════════════════════════════════════════════════════
// Request reading
// ══════════════════════════════════════════════════════════

std::string ForgeHttpServer::read_request(ForgeSocket& client)
{
    std::string request_data;
    char buffer[RECV_BUFFER_SIZE];

    while (true) {
        int bytes_read = client.recv(buffer, RECV_BUFFER_SIZE);

        if (bytes_read <= 0) {
            // 0 = client disconnected, -1 = error
            break;
        }

        request_data.append(buffer, bytes_read);

        // Safety check — don't let a client send an infinite request
        if (request_data.size() > MAX_REQUEST_SIZE) {
            FORGE_LOG_WARN("HTTP", "Request exceeded max size, dropping connection");
            return "";
        }

        // Check if we've received the full headers
        size_t header_end = request_data.find("\r\n\r\n");
        if (header_end == std::string::npos) {
            // Haven't received all headers yet — keep reading
            continue;
        }

        // Check if there's a Content-Length header telling us to expect a body
        // Simple approach: look for Content-Length in the raw data
        size_t cl_pos = request_data.find("Content-Length:");
        if (cl_pos == std::string::npos) {
            cl_pos = request_data.find("content-length:");
        }

        if (cl_pos != std::string::npos && cl_pos < header_end) {
            // Parse the content length value
            size_t value_start = cl_pos + 15;  // Length of "Content-Length:"
            size_t value_end = request_data.find("\r\n", value_start);
            std::string cl_value = request_data.substr(value_start, value_end - value_start);

            // Trim whitespace
            size_t first = cl_value.find_first_not_of(' ');
            if (first != std::string::npos) {
                cl_value = cl_value.substr(first);
            }

            try {
                size_t content_length = std::stoull(cl_value);
                size_t body_start = header_end + 4;
                size_t body_received = request_data.size() - body_start;

                if (body_received >= content_length) {
                    // We have the full body
                    break;
                }
                // Otherwise keep reading
            } catch (...) {
                // Bad Content-Length, just use what we have
                break;
            }
        } else {
            // No Content-Length — request is complete (GET, HEAD, etc.)
            break;
        }
    }

    return request_data;
}

} // namespace forge