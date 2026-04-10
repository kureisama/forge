#pragma once

#include <string>
#include <cstdint>

// ── Platform-specific includes ──
#ifdef FORGE_PLATFORM_WINDOWS
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <fcntl.h>
#endif

namespace forge {

// ── Platform-neutral socket type ──
// Windows uses SOCKET (unsigned 64-bit), POSIX uses int.
// We unify them behind one type.
#ifdef FORGE_PLATFORM_WINDOWS
    using SocketHandle = SOCKET;
    constexpr SocketHandle INVALID_SOCK = INVALID_SOCKET;
#else
    using SocketHandle = int;
    constexpr SocketHandle INVALID_SOCK = -1;
#endif

class ForgeSocket {
public:
    ForgeSocket();
    ~ForgeSocket();

    // No copying — each socket is a unique OS resource
    ForgeSocket(const ForgeSocket&) = delete;
    ForgeSocket& operator=(const ForgeSocket&) = delete;

    // Move is allowed — transfer ownership
    ForgeSocket(ForgeSocket&& other) noexcept;
    ForgeSocket& operator=(ForgeSocket&& other) noexcept;

    // ── Lifecycle ──

    // Initialize the platform socket system (Winsock on Windows, no-op on Linux)
    static bool initialize_system();
    static void shutdown_system();

    // Create a TCP socket
    bool create();

    // Close the socket
    void close();

    // Is the socket valid?
    bool is_valid() const;

    // ── Server operations ──

    // Bind to an address and port
    bool bind(const std::string& address, uint16_t port);

    // Start listening for connections
    bool listen(int backlog = 128);

    // Accept an incoming connection — returns a new socket for the client
    ForgeSocket accept();

    // ── Data transfer ──

    // Send raw bytes. Returns number of bytes sent, or -1 on error.
    int send(const char* data, int length);

    // Send a string (convenience wrapper)
    int send(const std::string& data);

    // Receive raw bytes into buffer. Returns bytes received, 0 on disconnect, -1 on error.
    int recv(char* buffer, int buffer_size);

    // ── Configuration ──

    // Allow reusing the address immediately after closing (prevents "address in use" errors)
    bool set_reuse_address(bool enabled);

    // Set socket to non-blocking mode
    bool set_non_blocking(bool enabled);

    // Get the raw handle (for advanced use)
    SocketHandle handle() const;

    // Get the last error as a human-readable string
    static std::string last_error();

private:
    SocketHandle m_handle;
};

} // namespace forge