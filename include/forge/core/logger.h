#pragma once

#include <string>
#include <mutex>
#include <iostream>
#include <sstream>
#include <chrono>
#include <iomanip>

namespace forge {

    // --- Log Levels ---
    enum class LogLevel {
        DEBUG = 0,
        INFO = 1,
        WARN = 2,
        ERR = 3,
        FATAL = 4
    };

    class ForgeLogger {
        public:
            // Singleton Access
            static ForgeLogger& instance();

            // Delete copy/move
            ForgeLogger(const ForgeLogger&) = delete;
            ForgeLogger& operator=(const ForgeLogger&) = delete;
            ForgeLogger(ForgeLogger&&) = delete;
            ForgeLogger& operator=(ForgeLogger&&) = delete;

            // Set the minimum level
            void set_level(LogLevel level);
            LogLevel get_level() const;

            // Core logging
            void log(LogLevel level, const std::string& module, const std::string& message);

            // Convenience methods
            void debug(const std::string& module, const std::string& message);
            void info(const std::string& module, const std::string& message);
            void warn(const std::string& module, const std::string& message);
            void error(const std::string& module, const std::string& message);
            void fatal(const std::string& module, const std::string& message);

        private:
            ForgeLogger();
            ~ForgeLogger();

            // Converts LogLevel enum to string
            static const char* level_to_string(LogLevel level);

            // Return ANSI color code
            static const char* level_to_color(LogLevel level);

            // Generates timestamp string for current time
            static std::string current_timestamp();

            LogLevel m_min_level;
            std::mutex m_mutex;
    };

    // --- Macros for conventional logging
    #define FORGE_LOG_DEBUG(module, msg)    ::forge::ForgeLogger::instance().debug(module, msg)
    #define FORGE_LOG_INFO(module, msg)     ::forge::ForgeLogger::instance().info(module, msg)
    #define FORGE_LOG_WARN(module, msg)     ::forge::ForgeLogger::instance().warn(module, msg)
    #define FORGE_LOG_ERROR(module, msg)    ::forge::ForgeLogger::instance().error(module, msg)
    #define FORGE_LOG_FATAL(module, msg)    ::forge::ForgeLogger::instance().fatal(module, msg)

} // namespace
