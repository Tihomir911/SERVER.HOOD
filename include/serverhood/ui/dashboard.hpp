#pragma once

#include "serverhood/core/monitoring_snapshot.hpp"

#include <ftxui/dom/elements.hpp>

#include <string>
#include <vector>

namespace serverhood::ui {

[[nodiscard]] ftxui::Element render_dashboard(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<std::string>& config_errors);

}
