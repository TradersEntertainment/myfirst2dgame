// st_log.cpp - Owner: ARCH.
#include "st_log.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace st {

std::string_view log_level_name(LogLevel level) {
    switch (level) {
        case LogLevel::Debug: return "debug";
        case LogLevel::Info: return "info";
        case LogLevel::Warn: return "warn";
        case LogLevel::Error: return "error";
    }
    return "?";
}

void Log::set_sink(LogSink sink) { sink_ = std::move(sink); }
void Log::set_min_level(LogLevel level) { min_level_ = level; }

void Log::write(LogLevel level, std::string_view message) {
    if (level == LogLevel::Error) ++errors_;
    if (level == LogLevel::Warn) ++warns_;
    if (static_cast<std::uint8_t>(level) < static_cast<std::uint8_t>(min_level_)) return;
    if (level != LogLevel::Debug) {
        constexpr std::size_t keep = 8;
        if (recent_.size() >= keep) recent_.erase(recent_.begin());
        recent_.emplace_back(message);
    }
    if (sink_) sink_(level, message);
}

void Log::reset_counts() {
    errors_ = 0;
    warns_ = 0;
}

}  // namespace st
