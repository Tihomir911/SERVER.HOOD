#pragma once

#include "serverhood/core/monitoring_snapshot.hpp"

#include <ftxui/dom/elements.hpp>

#include <vector>
#include <string>

namespace serverhood::ui {

[[nodiscard]] ftxui::Element render_overview_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_storage_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_network_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_services_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_docker_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_findings_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_errors_panel(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<std::string>& config_errors);

}
