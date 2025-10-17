#include "morfey/utils/logger.h"
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/msvc_sink.h>
#include <spdlog/pattern_formatter.h>
#include <mutex>
#include <filesystem>
#include <fstream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#include <Knownfolders.h>
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#endif

namespace Morfey {
namespace Utils {

static std::shared_ptr<spdlog::logger> g_logger = nullptr;
static std::mutex g_logger_mutex;



void InitMorfeyLogger() {
    std::lock_guard<std::mutex> lock(g_logger_mutex);
    
    // Already initialized
    if (g_logger) {
        return;
    }

    try {
        // Try multiple log paths (DAW sandboxing issues)
        std::vector<std::string> candidate_paths = {
            "c:\\morfey_v3\\morfey_v3.log",
            "c:\\temp\\morfey_v3.log",
            "morfey_v3.log"  // Current directory as last resort
        };

        std::string log_path;
        for (const auto& path : candidate_paths) {
            try {
                std::ofstream test(path, std::ios::app);
                if (test.is_open()) {
                    test.close();
                    log_path = path;
                    break;
                }
            } catch (...) {
                continue;
            }
        }

        if (log_path.empty()) {
            // Absolute fallback - use TEMP environment variable
#ifdef _WIN32
            char temp_path[MAX_PATH];
            if (GetTempPathA(MAX_PATH, temp_path)) {
                log_path = std::string(temp_path) + "morfey_v3.log";
            } else {
                log_path = "morfey_v3.log";
            }
#else
            log_path = "morfey_v3.log";
#endif
        }

        // Setup sinks: file + debugger (for immediate visibility)
        std::vector<spdlog::sink_ptr> sinks;
        sinks.emplace_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(log_path, true));
#ifdef _WIN32
        sinks.emplace_back(std::make_shared<spdlog::sinks::msvc_sink_mt>());
#endif

        g_logger = std::make_shared<spdlog::logger>("morfey", sinks.begin(), sinks.end());
        
        // Set pattern: [timestamp] [thread id] [level] message
        g_logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [thread %t] [%^%l%$] %v");
        
        // Set level to trace (log everything)
        g_logger->set_level(spdlog::level::trace);
        
        // CRITICAL: Flush on every log (so we don't lose logs on crash)
        g_logger->flush_on(spdlog::level::trace);
        
        // Register as default logger
        spdlog::set_default_logger(g_logger);
        
        // Log initialization
        g_logger->info("====================================");
        g_logger->info("Morfey v3 Logger Initialized");
        g_logger->info("Log file: {}", log_path);
        g_logger->info("====================================");

#ifdef _WIN32
        // Diagnostic messagebox to confirm initialization
        std::string msg = "Logger initialized!\nPath: " + log_path;
        MessageBoxA(nullptr, msg.c_str(), "Morfey Logger", MB_OK | MB_ICONINFORMATION);
#endif
        
    } catch (const spdlog::spdlog_ex& ex) {
        // Fallback to stderr if file logger fails
        fprintf(stderr, "Failed to initialize Morfey logger: %s\n", ex.what());
#ifdef _WIN32
        std::string err_msg = "Logger FAILED!\nError: " + std::string(ex.what());
        MessageBoxA(nullptr, err_msg.c_str(), "Morfey Logger ERROR", MB_OK | MB_ICONERROR);
#endif
    }
}

std::shared_ptr<spdlog::logger> GetMorfeyLogger() {
    std::lock_guard<std::mutex> lock(g_logger_mutex);
    return g_logger;
}

void ShutdownMorfeyLogger() {
    std::lock_guard<std::mutex> lock(g_logger_mutex);
    
    if (g_logger) {
        g_logger->info("====================================");
        g_logger->info("Morfey Logger Shutting Down");
        g_logger->info("====================================");
        g_logger->flush();
        spdlog::shutdown();
        g_logger = nullptr;
    }
}

} // namespace Utils
} // namespace Morfey
