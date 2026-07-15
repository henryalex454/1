#ifndef CORE_LOGGING_H
#define CORE_LOGGING_H

#if defined(__ANDROID__)
#include <android/log.h>
#else
#ifndef ANDROID_LOG_DEBUG
#define ANDROID_LOG_DEBUG 3
#endif
#ifndef ANDROID_LOG_INFO
#define ANDROID_LOG_INFO 4
#endif
#ifndef ANDROID_LOG_WARN
#define ANDROID_LOG_WARN 5
#endif
#ifndef ANDROID_LOG_ERROR
#define ANDROID_LOG_ERROR 6
#endif
#ifndef ANDROID_LOG_FATAL
#define ANDROID_LOG_FATAL 7
#endif
#endif
#include <string>
#include <system_error>
#include <variant>
#include <functional>

namespace recon::core {

enum class LogLevel {
    LOG_DEBUG = ANDROID_LOG_DEBUG,
    LOG_INFO = ANDROID_LOG_INFO,
    LOG_WARN = ANDROID_LOG_WARN,
    LOG_ERROR = ANDROID_LOG_ERROR,
    LOG_FATAL = ANDROID_LOG_FATAL
};

/**
 * Configure global native logging options.
 */
class Logger {
public:
    static Logger& getInstance();

    void setMinLogLevel(LogLevel level);
    LogLevel getMinLogLevel() const;

    void log(LogLevel level, const char* tag, const char* file, int line, const char* format, ...);

private:
    Logger() = default;
    LogLevel min_level_ = LogLevel::LOG_DEBUG;
};

// Logging Macros
#define RECON_LOGD(tag, fmt, ...) ::recon::core::Logger::getInstance().log(::recon::core::LogLevel::LOG_DEBUG, tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define RECON_LOGI(tag, fmt, ...) ::recon::core::Logger::getInstance().log(::recon::core::LogLevel::LOG_INFO, tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define RECON_LOGW(tag, fmt, ...) ::recon::core::Logger::getInstance().log(::recon::core::LogLevel::LOG_WARN, tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define RECON_LOGE(tag, fmt, ...) ::recon::core::Logger::getInstance().log(::recon::core::LogLevel::LOG_ERROR, tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define RECON_LOGF(tag, fmt, ...) ::recon::core::Logger::getInstance().log(::recon::core::LogLevel::LOG_FATAL, tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

/**
 * Assertion Macro
 * In development, assertions print details and can abort or raise signals.
 * In production/release, assertions fail gracefully or log errors without crashing.
 */
#ifdef NDEBUG
#define RECON_ASSERT(condition, tag, message) \
    do { \
        if (!(condition)) { \
            RECON_LOGE(tag, "ASSERTION FAILED: %s (File: %s, Line: %d)", message, __FILE__, __LINE__); \
        } \
    } while (0)
#else
#define RECON_ASSERT(condition, tag, message) \
    do { \
        if (!(condition)) { \
            RECON_LOGF(tag, "FATAL ASSERTION FAILED: %s (File: %s, Line: %d)", message, __FILE__, __LINE__); \
            g_assertion_failure_handler(message, __FILE__, __LINE__); \
        } \
    } while (0)
#endif

// Global handler for testing and handling fatal assertions
extern std::function<void(const char*, const char*, int)> g_assertion_failure_handler;

/**
 * Robust Result Type (Similar to std::expected in C++23) for exception-free error propagation.
 */
template <typename T, typename E>
class Result {
public:
    Result(const T& value) : data_(value) {}
    Result(T&& value) : data_(std::move(value)) {}
    Result(const E& error) : data_(error) {}
    Result(E&& error) : data_(std::move(error)) {}

    bool is_ok() const { return std::holds_alternative<T>(data_); }
    bool is_err() const { return std::holds_alternative<E>(data_); }

    const T& value() const { return std::get<T>(data_); }
    T& value() { return std::get<T>(data_); }

    const E& error() const { return std::get<E>(data_); }
    E& error() { return std::get<E>(data_); }

private:
    std::variant<T, E> data_;
};

enum class ErrorCode {
    SUCCESS = 0,
    INVALID_ARGUMENT = 1,
    OUT_OF_BOUNDS = 2,
    OUT_OF_MEMORY = 3,
    TIMEOUT = 4,
    SHUTDOWN = 5,
    PIPELINE_ERROR = 6
};

inline std::string errorToString(ErrorCode code) {
    switch (code) {
        case ErrorCode::SUCCESS: return "SUCCESS";
        case ErrorCode::INVALID_ARGUMENT: return "INVALID_ARGUMENT";
        case ErrorCode::OUT_OF_BOUNDS: return "OUT_OF_BOUNDS";
        case ErrorCode::OUT_OF_MEMORY: return "OUT_OF_MEMORY";
        case ErrorCode::TIMEOUT: return "TIMEOUT";
        case ErrorCode::SHUTDOWN: return "SHUTDOWN";
        case ErrorCode::PIPELINE_ERROR: return "PIPELINE_ERROR";
        default: return "UNKNOWN_ERROR";
    }
}

} // namespace recon::core

#endif // CORE_LOGGING_H
