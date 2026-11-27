// st_log.h - log sink and logger. Owner: ARCH.
// The core never prints. Every message goes to the platform's LogSink (Unreal: UE_LOG in the
// shell; native: stderr). Errors are returned as values; logging is for humans.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace st {

enum class LogLevel : std::uint8_t { Debug, Info, Warn, Error };

// Called synchronously from inside Game calls. Must not call back into Game.
using LogSink = std::function<void(LogLevel level, std::string_view message)>;

std::string_view log_level_name(LogLevel level);

class Log {
public:
    void set_sink(LogSink sink);
    void set_min_level(LogLevel level);
    void write(LogLevel level, std::string_view message);
    void debug(std::string_view message) { write(LogLevel::Debug, message); }
    void info(std::string_view message) { write(LogLevel::Info, message); }
    void warn(std::string_view message) { write(LogLevel::Warn, message); }
    void error(std::string_view message) { write(LogLevel::Error, message); }

    std::int32_t error_count() const { return errors_; }
    std::int32_t warn_count() const { return warns_; }
    void reset_counts();
    // Last few Info+ lines (oldest first) for the F1 overlay.
    const std::vector<std::string>& recent() const { return recent_; }

private:
    LogSink sink_;
    LogLevel min_level_ = LogLevel::Info;
    std::int32_t errors_ = 0;
    std::int32_t warns_ = 0;
    std::vector<std::string> recent_;
};

}  // namespace st
