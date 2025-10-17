#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
int main() {
    auto logger = spdlog::basic_logger_mt("test", "C:\\morfey_v3\\test_spdlog.log");
    logger->info("Test message");
    logger->flush();
    return 0;
}
