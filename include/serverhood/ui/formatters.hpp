#pragma once

#include "serverhood/agents/agent.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace serverhood::ui {

[[nodiscard]] std::string format_bytes(std::uint64_t bytes);
[[nodiscard]] std::string format_percent(double value);
[[nodiscard]] std::string format_rate(
    const std::optional<double>& bytes_per_second);
[[nodiscard]] std::string format_duration(
    std::chrono::milliseconds duration);
[[nodiscard]] std::string format_severity(
    agents::FindingSeverity severity);
[[nodiscard]] std::string make_meter(double value, std::size_t width = 12);

}
