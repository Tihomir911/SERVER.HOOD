#include "serverhood/ui/formatters.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace serverhood::ui {

std::string format_bytes(std::uint64_t bytes) {
    constexpr double base = 1024.0;
    constexpr const char* units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    double value = static_cast<double>(bytes);
    std::size_t unit = 0;

    while (value >= base && unit < 4) {
        value /= base;
        ++unit;
    }

    std::ostringstream output;
    if (unit == 0) {
        output << bytes << ' ' << units[unit];
    } else {
        output << std::fixed << std::setprecision(1)
               << value << ' ' << units[unit];
    }
    return output.str();
}

std::string format_percent(double value) {
    if (!std::isfinite(value)) {
        return "n/a";
    }

    std::ostringstream output;
    output << std::fixed << std::setprecision(1)
           << std::clamp(value, 0.0, 100.0) << '%';
    return output.str();
}

std::string format_rate(const std::optional<double>& bytes_per_second) {
    if (!bytes_per_second.has_value() ||
        !std::isfinite(*bytes_per_second) || *bytes_per_second < 0.0) {
        return "--";
    }

    const auto rate = static_cast<std::uint64_t>(*bytes_per_second);
    return format_bytes(rate) + "/s";
}

std::string format_duration(std::chrono::milliseconds duration) {
    const auto total_seconds = std::max<std::int64_t>(
        0, std::chrono::duration_cast<std::chrono::seconds>(duration).count());
    const auto hours = total_seconds / 3600;
    const auto minutes = (total_seconds % 3600) / 60;
    const auto seconds = total_seconds % 60;

    std::ostringstream output;
    output << std::setfill('0') << std::setw(2) << hours << ':'
           << std::setw(2) << minutes << ':'
           << std::setw(2) << seconds;
    return output.str();
}

std::string format_severity(agents::FindingSeverity severity) {
    switch (severity) {
        case agents::FindingSeverity::info:
            return "INFO";
        case agents::FindingSeverity::warning:
            return "WARNING";
        case agents::FindingSeverity::critical:
            return "CRITICAL";
    }
    return "UNKNOWN";
}

std::string make_meter(double value, std::size_t width) {
    if (!std::isfinite(value)) {
        return "[" + std::string(width, '?') + "]";
    }

    const double normalized = std::clamp(value, 0.0, 100.0) / 100.0;
    const auto filled = static_cast<std::size_t>(
        std::lround(normalized * static_cast<double>(width)));
    return "[" + std::string(filled, '#') +
           std::string(width - filled, '-') + "]";
}

}
