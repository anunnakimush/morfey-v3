#include "morfey/utils/logger.h"
#include <iostream>

int main() {
    MORFEY_LOG_INFO("Test log from standalone exe");
    MORFEY_LOG_WARN("Warning test");
    MORFEY_LOG_ERROR("Error test");
    std::cout << "Check C:\\morfey_v3\\morfey_v3.log" << std::endl;
    return 0;
}
