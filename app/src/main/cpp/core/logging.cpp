#include "logging.h"
#include <cstdio>
#include <cstdarg>
#include <cstdlib>

namespace recon::core {

// Default assertion failure behavior: abort execution
std::function<void(const char*, const char*, int)> g_assertion_failure_handler = [](const char* msg, const char* file, int line) {
    // In test environment, we might override this to throw or capture.
    // In production/debug, standard behavior is abort() to avoid continuing in corrupt state.
    std::abort();
};

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

void Logger::setMinLogLevel(LogLevel level) {
    min_level_ = level;
}

LogLevel Logger::getMinLogLevel() const {
    return min_level_;
}

void Logger::log(LogLevel level, const char* tag, const char* file, int line, const char* format, ...) {
    if (static_cast<int>(level) < static_cast<int>(min_level_)) {
        return;
    }

    // Format the message
    char message_buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(message_buffer, sizeof(message_buffer), format, args);
    va_end(args);

    // Format metadata header (file and line number)
    char full_buffer[1280];
    snprintf(full_buffer, sizeof(full_buffer), "[%s:%d] %s", file, line, message_buffer);

#if defined(__ANDROID__)
    __android_log_write(static_cast<int>(level), tag, full_buffer);
#else
    std::fprintf(stderr, "%s\n", full_buffer);
#endif
}

} // namespace recon::core
