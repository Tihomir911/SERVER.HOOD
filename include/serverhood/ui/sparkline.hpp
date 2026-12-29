#pragma once

#include "serverhood/core/metrics_history.hpp"

#include <string>
#include <vector>

namespace serverhood::ui {

[[nodiscard]] std::string make_sparkline(
    const std::vector<core::MetricSample>& samples,
    std::size_t width = 32,
    bool zero_based = false);

}
