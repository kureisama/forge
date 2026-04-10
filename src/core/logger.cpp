#include <forge/core/logger.h>

#ifdef FORGE_PLATFORM_WINDOWS
    #include <windows.h>
#endif

namespace forge {

    // -- Singleton
    ForgeLogger& ForgeLogger::instance() {
        static ForgeLogger logger;
        return logger;
    }

    // -- Destructor
    ForgeLogger::~ForgeLogger() = default;

    // -- Constructor
    ForgeLogger::ForgeLogger() : m_min_level(LogLevel::DEBUG) {
        #ifdef FORGE_PLATFORM_WINDOWS
            // Enable ANSI escape codes on Windows 10+ console
            HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
            if (console != INVALID_HANDLE_VALUE) {
                DWORD mode = 0;
                if(GetConsoleMode(console, &mode)) {
                    SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
                }
            }
        #endif
    }

    // --- Lever control
    void ForgeLogger::set_level(LogLevel level) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_min_level = level;
    }

    LogLevel ForgeLogger::get_level() const {
        return m_min_level;
    }

    // -- Core log method
    void ForgeLogger::log(LogLevel level, const std::string& module, const std::string& message) {
        // Skip if below minimum level
        if (level < m_min_level) {
            return;
        }

        // Build the log line
        std::ostringstream oss;
        oss << level_to_color(level)
            << "[" << current_timestamp() << "] "
            << "[" << level_to_string(level) << "] "
            << "[" << module << "] "
            << message
            << "\033[0m";

        // Lock and write
        std::lock_guard<std::mutex> lock(m_mutex);
        std::cout << oss.str() << std::endl;
    }

    // --- Convenience methods
    void ForgeLogger::debug(const std::string& module, const std::string& message) {
        log(LogLevel::DEBUG, module, message);
    }

    void ForgeLogger::info(const std::string& module, const std::string& message) {
        log(LogLevel::INFO, module, message);
    }

    void ForgeLogger::warn(const std::string& module, const std::string& message) {
        log(LogLevel::WARN, module, message);
    }

    void ForgeLogger::error(const std::string& module, const std::string& message) {
        log(LogLevel::ERR, module, message);
    }

    void ForgeLogger::fatal(const std::string& module, const std::string& message) {
        log(LogLevel::FATAL, module, message);
    }

    // -- Level to string
    const char* ForgeLogger::level_to_string(LogLevel level) {
        switch (level) {
            case LogLevel::DEBUG: return "DEBUG";
            case LogLevel::INFO: return "INFO";
            case LogLevel::WARN: return "WARN";
            case LogLevel::ERR: return "ERROR";
            case LogLevel::FATAL: return "FATAL";
            default:              return "?????";
        }
    }

    // -- Level to ANSI color
    const char* ForgeLogger::level_to_color(LogLevel level) {
        switch (level) {
            case LogLevel::DEBUG: return "\033[36m";    // Cyan
            case LogLevel::INFO:  return "\033[32m";    // Green
            case LogLevel::WARN:  return "\033[33m";    // Yellow
            case LogLevel::ERR:   return "\033[31m";    // Red
            case LogLevel::FATAL: return "\033[35;1m";  // Bright Magenta
            default:              return "\033[0m";     // Reset
        }
    }

    // -- Timestamp
    std::string ForgeLogger::current_timestamp() {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch() % 1000);

        std::tm local_time;
        #ifdef _WIN32
            // Windows: localtime_s(tm* dest, const time_t* source)
            localtime_s(&local_time, &time);
        #else
            // POSIX: localtime_r(const time_t* source, tm* dest)
            localtime_r(&time, &local_time);
        #endif

        std::ostringstream oss;
        oss << std::put_time(&local_time, "%H:%M:%S")
            << "." << std::setfill('0') << std::setw(3) << ms.count();
        return oss.str();
    }
}