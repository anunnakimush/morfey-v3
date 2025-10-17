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

// Convenience macros for logging
#define MORFEY_LOG_TRACE(...)    if (auto logger = Morfey::Utils::GetMorfeyLogger()) { logger->trace(__VA_ARGS__); }
#define MORFEY_LOG_DEBUG(...)    if (auto logger = Morfey::Utils::GetMorfeyLogger()) { logger->debug(__VA_ARGS__); }
#define MORFEY_LOG_INFO(...)     if (auto logger = Morfey::Utils::GetMorfeyLogger()) { logger->info(__VA_ARGS__); }
#define MORFEY_LOG_WARN(...)     if (auto logger = Morfey::Utils::GetMorfeyLogger()) { logger->warn(__VA_ARGS__); }
#define MORFEY_LOG_ERROR(...)    if (auto logger = Morfey::Utils::GetMorfeyLogger()) { logger->error(__VA_ARGS__); }
#define MORFEY_LOG_CRITICAL(...) if (auto logger = Morfey::Utils::GetMorfeyLogger()) { logger->critical(__VA_ARGS__); }
