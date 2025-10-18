#include "morfey/utils/logger.h"
#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/pattern_formatter.h>
#include <mutex>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#pragma comment(lib, "shell32.lib")
#endif

namespace Morfey {
namespace Utils {

static std::shared_ptr<spdlog::logger> g_logger = nullptr;
static std::mutex g_logger_mutex;

// CRITICAL: Global initializer to log DLL load IMMEDIATELY
// This runs BEFORE any other code when DLL is loaded
namespace {
    struct LoggerEarlyInit {
        LoggerEarlyInit() {
            // Try to write SOMETHING to disk to prove DLL loaded
            FILE* f = fopen("C:\\morfey_v3\\dll_loaded.txt", "a");
            if (f) {
                fprintf(f, "[DLL LOAD] Thread: %lu\n", GetCurrentThreadId());
                fclose(f);
            }
            
            // Also try to init logger immediately
            InitMorfeyLogger();
        }
    };
    
    // This will execute when DLL loads, before any VST3 code!
    static LoggerEarlyInit g_early_init;
}

void InitMorfeyLogger() {
    std::lock_guard<std::mutex> lock(g_logger_mutex);
    
    // Already initialized
    if (g_logger) {
        return;
    }

    try {
        // Get log file path: project directory for development
        std::string log_path;
        
#ifdef _WIN32
        // Development: log to project directory for easy access
        log_path = "c:\\morfey_v3\\morfey_v3.log";
#else
        log_path = "morfey_v3.log";
#endif

        // FIX: APPEND mode instead of truncate!
        // VST3 host loads DLL multiple times:
        //   1. Scan for metadata → logger init → write to file → DLL unload
        //   2. Use plugin → DLL reload → logger init AGAIN!
        // Without append, second init overwrites first logs!
        auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            log_path, 
            1024 * 1024 * 10,  // 10 MB max size
            3,                  // 3 rotated files
            false               // ← APPEND mode (don't truncate on open)
        );
        
        g_logger = std::make_shared<spdlog::logger>("morfey", file_sink);
        
        // Set pattern: [timestamp] [thread id] [level] message
        g_logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [thread %t] [%^%l%$] %v");
        
        // Set level to trace (log everything)
        g_logger->set_level(spdlog::level::trace);
        
        // CRITICAL: Flush on EVERY log! (crash-safe logging)
        // Performance impact is minimal compared to losing crash logs
        g_logger->flush_on(spdlog::level::trace);
        
        // Register as default logger
        spdlog::set_default_logger(g_logger);
        
        // Log initialization with DLL load info
        g_logger->info("====================================");
        g_logger->info("Morfey v3 Logger Initialized (DLL Load)");
        g_logger->info("Log file: {} (APPEND MODE)", log_path);
        g_logger->info("Thread ID: {}", GetCurrentThreadId());
        g_logger->info("====================================");
        
    } catch (const spdlog::spdlog_ex& ex) {
        // Fallback to stderr if file logger fails
        fprintf(stderr, "Failed to initialize Morfey logger: %s\n", ex.what());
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
