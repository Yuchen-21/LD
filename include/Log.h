#ifndef CAN_TEST_LOG_H
#define CAN_TEST_LOG_H

#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>

namespace TrackedVehicleCAN {

inline void logPrint(const char* level, const char* fmt, ...) {
    std::fprintf(stderr, "[%s] ", level);
    va_list args;
    va_start(args, fmt);
    std::vfprintf(stderr, fmt, args);
    va_end(args);
    std::fprintf(stderr, "\n");
}

}  // namespace TrackedVehicleCAN

#define LOG_INFO(...) ::TrackedVehicleCAN::logPrint("INFO", __VA_ARGS__)
#define LOG_WARN(...) ::TrackedVehicleCAN::logPrint("WARN", __VA_ARGS__)
#define LOG_ERROR(...) ::TrackedVehicleCAN::logPrint("ERROR", __VA_ARGS__)
#define LOG_DEBUG(...) ::TrackedVehicleCAN::logPrint("DEBUG", __VA_ARGS__)

#define LOG_ONCE_IMPL(log_macro, ...)                                   \
    do {                                                                \
        static std::atomic<bool> _logged(false);                        \
        bool _expected = false;                                         \
        if (_logged.compare_exchange_strong(_expected, true)) {         \
            log_macro(__VA_ARGS__);                                     \
        }                                                               \
    } while (0)

#define LOG_THROTTLE_IMPL(period_sec, log_macro, ...)                   \
    do {                                                                \
        static auto _last = std::chrono::steady_clock::time_point::min(); \
        auto _now = std::chrono::steady_clock::now();                   \
        if (_last == std::chrono::steady_clock::time_point::min() ||    \
            std::chrono::duration<double>(_now - _last).count() >= (period_sec)) { \
            _last = _now;                                               \
            log_macro(__VA_ARGS__);                                     \
        }                                                               \
    } while (0)

#define LOG_INFO_ONCE(...) LOG_ONCE_IMPL(LOG_INFO, __VA_ARGS__)
#define LOG_WARN_ONCE(...) LOG_ONCE_IMPL(LOG_WARN, __VA_ARGS__)

#define LOG_INFO_THROTTLE(period_sec, ...) LOG_THROTTLE_IMPL(period_sec, LOG_INFO, __VA_ARGS__)
#define LOG_WARN_THROTTLE(period_sec, ...) LOG_THROTTLE_IMPL(period_sec, LOG_WARN, __VA_ARGS__)
#define LOG_DEBUG_THROTTLE(period_sec, ...) LOG_THROTTLE_IMPL(period_sec, LOG_DEBUG, __VA_ARGS__)

#endif  // CAN_TEST_LOG_H
