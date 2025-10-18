#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <memory>

namespace Morfey {
namespace Utils {

/**
 * @brief Initialize Morfey logger
 * 
 * Creates a rotating file logger in %LOCALAPPDATA%\Morfey\morfey_v3.log
 * This function is thread-safe and can be called multiple times (only first call initializes)
 * 
 * Format: [timestamp] [thread id] [level] message
 * Example: [2025-10-17 15:30:45.123] [thread 12345] [info] Message here
 */
void InitMorfeyLogger();

/**
 * @brief Get the global Morfey logger instance
 * @return Shared pointer to logger, or nullptr if not initialized
 */
std::shared_ptr<spdlog::logger> GetMorfeyLogger();

/**
 * @brief Shutdown logger and flush all buffers
 */
void ShutdownMorfeyLogger();

} // namespace Utils
} // namespace Morfey

// Convenience macros for logging with lazy initialization
// AUTO-INIT: If logger not initialized, initialize it on first log call
#define MORFEY_LOG_TRACE(...)    do { auto logger = Morfey::Utils::GetMorfeyLogger(); if (!logger) { Morfey::Utils::InitMorfeyLogger(); logger = Morfey::Utils::GetMorfeyLogger(); } if (logger) { logger->trace(__VA_ARGS__); } } while(0)
#define MORFEY_LOG_DEBUG(...)    do { auto logger = Morfey::Utils::GetMorfeyLogger(); if (!logger) { Morfey::Utils::InitMorfeyLogger(); logger = Morfey::Utils::GetMorfeyLogger(); } if (logger) { logger->debug(__VA_ARGS__); } } while(0)
#define MORFEY_LOG_INFO(...)     do { auto logger = Morfey::Utils::GetMorfeyLogger(); if (!logger) { Morfey::Utils::InitMorfeyLogger(); logger = Morfey::Utils::GetMorfeyLogger(); } if (logger) { logger->info(__VA_ARGS__); } } while(0)
#define MORFEY_LOG_WARN(...)     do { auto logger = Morfey::Utils::GetMorfeyLogger(); if (!logger) { Morfey::Utils::InitMorfeyLogger(); logger = Morfey::Utils::GetMorfeyLogger(); } if (logger) { logger->warn(__VA_ARGS__); } } while(0)
#define MORFEY_LOG_ERROR(...)    do { auto logger = Morfey::Utils::GetMorfeyLogger(); if (!logger) { Morfey::Utils::InitMorfeyLogger(); logger = Morfey::Utils::GetMorfeyLogger(); } if (logger) { logger->error(__VA_ARGS__); } } while(0)
#define MORFEY_LOG_CRITICAL(...) do { auto logger = Morfey::Utils::GetMorfeyLogger(); if (!logger) { Morfey::Utils::InitMorfeyLogger(); logger = Morfey::Utils::GetMorfeyLogger(); } if (logger) { logger->critical(__VA_ARGS__); } } while(0)
