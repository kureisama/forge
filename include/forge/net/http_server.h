#pragma once

#include <string>
#include <atomic>
#include <thread>
#include <functional>
#include <forge/net/socket.h>
#include <forge/net/router.h>

namespace forge {

class ForgeHttpServer {
public:
    ForgeHttpServer();
    ~ForgeHttpServer();

    // No copying
    ForgeHttpServer(const ForgeHttpServer&) = delete;
    ForgeHttpServer& operator=(const ForgeHttpServer&) = delete;

    // ── Configuration ──

    // Set the address and port to listen on
    void set_address(const std::string& address, uint16_t port);

    // Get a reference to the router for registering routes
    ForgeRouter& router();

    // ── Lifecycle ──

    // Start the server (blocking — runs the accept loop on the calling thread)
    bool start();

    // Start the server on a background thread (non-blocking)
    bool start_async();

    // Signal the server to stop
    void stop();

    // Is the server currently running?
    bool is_running() const;

    // Get the port the server is listening on
    uint16_t port() const;

private:
    // The main accept loop — waits for connections and handles them
    void accept_loop();

    // Handle a single client connection
    void handle_client(ForgeSocket client);

    // Read the full HTTP request from the socket
    std::string read_request(ForgeSocket& client);

    std::string m_address;
    uint16_t m_port;
    ForgeSocket m_server_socket;
    ForgeRouter m_router;

    std::atomic<bool> m_running{false};
    std::thread m_server_thread;

    static constexpr int MAX_REQUEST_SIZE = 1024 * 1024;  // 1 MB max request
    static constexpr int RECV_BUFFER_SIZE = 8192;          // 8 KB read chunks
};

} // namespace forge