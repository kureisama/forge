#include <forge/net/socket.h>
#include <forge/core/logger.h>

namespace forge {

// ══════════════════════════════════════════════════════════
// Lifecycle
// ══════════════════════════════════════════════════════════

ForgeSocket::ForgeSocket()
    : m_handle(INVALID_SOCK)
{
}

ForgeSocket::~ForgeSocket()
{
    close();
}

// ── Move constructor ──
ForgeSocket::ForgeSocket(ForgeSocket&& other) noexcept
    : m_handle(other.m_handle)
{
    other.m_handle = INVALID_SOCK;
}

// ── Move assignment ──
ForgeSocket& ForgeSocket::operator=(ForgeSocket&& other) noexcept
{
    if (this != &other) {
        close();                        // Close our current socket if any
        m_handle = other.m_handle;      // Take ownership
        other.m_handle = INVALID_SOCK;  // Invalidate the source
    }
    return *this;
}

// ══════════════════════════════════════════════════════════
// Platform initialization
// ══════════════════════════════════════════════════════════

bool ForgeSocket::initialize_system()
{
#ifdef FORGE_PLATFORM_WINDOWS
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        FORGE_LOG_FATAL("Socket", "WSAStartup failed with error: " + std::to_string(result));
        return false;
    }
    FORGE_LOG_DEBUG("Socket", "Winsock 2.2 initialized");
#endif
    return true;
}

void ForgeSocket::shutdown_system()
{
#ifdef FORGE_PLATFORM_WINDOWS
    WSACleanup();
    FORGE_LOG_DEBUG("Socket", "Winsock cleaned up");
#endif
}

// ══════════════════════════════════════════════════════════
// Socket creation and closing
// ══════════════════════════════════════════════════════════

bool ForgeSocket::create()
{
    // AF_INET = IPv4, SOCK_STREAM = TCP, IPPROTO_TCP = TCP protocol
    m_handle = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (m_handle == INVALID_SOCK) {
        FORGE_LOG_ERROR("Socket", "Failed to create socket: " + last_error());
        return false;
    }

    FORGE_LOG_DEBUG("Socket", "TCP socket created");
    return true;
}

void ForgeSocket::close()
{
    if (m_handle != INVALID_SOCK) {
#ifdef FORGE_PLATFORM_WINDOWS
        ::closesocket(m_handle);
#else
        ::close(m_handle);
#endif
        m_handle = INVALID_SOCK;
    }
}

bool ForgeSocket::is_valid() const
{
    return m_handle != INVALID_SOCK;
}

// ══════════════════════════════════════════════════════════
// Server operations
// ══════════════════════════════════════════════════════════

bool ForgeSocket::bind(const std::string& address, uint16_t port)
{
    sockaddr_in addr{};
    addr.sin_family = AF_INET;               // IPv4
    addr.sin_port = htons(port);              // Convert port to network byte order

    // Convert string address to binary
    if (address == "0.0.0.0" || address.empty()) {
        addr.sin_addr.s_addr = INADDR_ANY;   // Listen on all interfaces
    } else {
        // inet_pton converts "127.0.0.1" → binary representation
        if (inet_pton(AF_INET, address.c_str(), &addr.sin_addr) <= 0) {
            FORGE_LOG_ERROR("Socket", "Invalid address: " + address);
            return false;
        }
    }

    int result = ::bind(m_handle, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    if (result < 0) {
        FORGE_LOG_ERROR("Socket", "Bind failed on " + address + ":" + std::to_string(port) + " — " + last_error());
        return false;
    }

    FORGE_LOG_DEBUG("Socket", "Bound to " + address + ":" + std::to_string(port));
    return true;
}

bool ForgeSocket::listen(int backlog)
{
    int result = ::listen(m_handle, backlog);
    if (result < 0) {
        FORGE_LOG_ERROR("Socket", "Listen failed: " + last_error());
        return false;
    }

    FORGE_LOG_DEBUG("Socket", "Listening with backlog " + std::to_string(backlog));
    return true;
}

ForgeSocket ForgeSocket::accept()
{
    sockaddr_in client_addr{};
#ifdef FORGE_PLATFORM_WINDOWS
    int addr_len = sizeof(client_addr);
#else
    socklen_t addr_len = sizeof(client_addr);
#endif

    SocketHandle client_handle = ::accept(m_handle, reinterpret_cast<sockaddr*>(&client_addr), &addr_len);

    ForgeSocket client;
    if (client_handle == INVALID_SOCK) {
        FORGE_LOG_ERROR("Socket", "Accept failed: " + last_error());
        return client;  // Returns invalid socket
    }

    // Transfer the raw handle into the ForgeSocket
    client.m_handle = client_handle;

    // Log the client's IP address
    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, ip_str, sizeof(ip_str));
    FORGE_LOG_DEBUG("Socket", "Accepted connection from " + std::string(ip_str)
        + ":" + std::to_string(ntohs(client_addr.sin_port)));

    return client;
}

// ══════════════════════════════════════════════════════════
// Data transfer
// ══════════════════════════════════════════════════════════

int ForgeSocket::send(const char* data, int length)
{
    int result = ::send(m_handle, data, length, 0);
    if (result < 0) {
        FORGE_LOG_ERROR("Socket", "Send failed: " + last_error());
    }
    return result;
}

int ForgeSocket::send(const std::string& data)
{
    return send(data.c_str(), static_cast<int>(data.size()));
}

int ForgeSocket::recv(char* buffer, int buffer_size)
{
    int result = ::recv(m_handle, buffer, buffer_size, 0);
    if (result < 0) {
        FORGE_LOG_ERROR("Socket", "Recv failed: " + last_error());
    }
    return result;
}

// ══════════════════════════════════════════════════════════
// Configuration
// ══════════════════════════════════════════════════════════

bool ForgeSocket::set_reuse_address(bool enabled)
{
    int opt = enabled ? 1 : 0;
    int result = ::setsockopt(m_handle, SOL_SOCKET, SO_REUSEADDR,
        reinterpret_cast<const char*>(&opt), sizeof(opt));

    if (result < 0) {
        FORGE_LOG_ERROR("Socket", "Failed to set SO_REUSEADDR: " + last_error());
        return false;
    }
    return true;
}

bool ForgeSocket::set_non_blocking(bool enabled)
{
#ifdef FORGE_PLATFORM_WINDOWS
    u_long mode = enabled ? 1 : 0;
    int result = ioctlsocket(m_handle, FIONBIO, &mode);
    if (result != 0) {
        FORGE_LOG_ERROR("Socket", "Failed to set non-blocking: " + last_error());
        return false;
    }
#else
    int flags = fcntl(m_handle, F_GETFL, 0);
    if (flags < 0) {
        FORGE_LOG_ERROR("Socket", "Failed to get socket flags: " + last_error());
        return false;
    }

    if (enabled) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }

    if (fcntl(m_handle, F_SETFL, flags) < 0) {
        FORGE_LOG_ERROR("Socket", "Failed to set non-blocking: " + last_error());
        return false;
    }
#endif
    return true;
}

SocketHandle ForgeSocket::handle() const
{
    return m_handle;
}

// ══════════════════════════════════════════════════════════
// Error reporting
// ══════════════════════════════════════════════════════════

std::string ForgeSocket::last_error()
{
#ifdef FORGE_PLATFORM_WINDOWS
    int error_code = WSAGetLastError();
    char* msg = nullptr;
    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        error_code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPSTR>(&msg),
        0,
        nullptr
    );

    std::string error_msg = msg ? msg : "Unknown error " + std::to_string(error_code);
    if (msg) {
        LocalFree(msg);
    }
    return error_msg;
#else
    return std::string(strerror(errno));
#endif
}

} // namespace forge