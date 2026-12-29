#pragma once

#include "serverhood/ai/ai_provider.hpp"
#include "serverhood/agents/watchdog_advisor.hpp"
#include "serverhood/core/event_log.hpp"
#include "serverhood/core/metrics_history.hpp"
#include "serverhood/core/monitoring_snapshot.hpp"

#include <ftxui/dom/elements.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace serverhood::ui {

[[nodiscard]] ftxui::Element render_overview_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_storage_panel(
    const core::MonitoringSnapshot& snapshot,
    std::size_t selected_mount);
[[nodiscard]] ftxui::Element render_network_panel(
    const core::MonitoringSnapshot& snapshot,
    const core::MetricsHistory& history,
    std::size_t selected_address);
[[nodiscard]] ftxui::Element render_services_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_docker_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_findings_panel(
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_errors_panel(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<std::string>& config_errors);
[[nodiscard]] ftxui::Element render_history_panel(
    const core::MetricsHistory& history,
    const core::MonitoringSnapshot& snapshot);
[[nodiscard]] ftxui::Element render_events_panel(
    const core::EventLog& event_log);
[[nodiscard]] ftxui::Element render_watchdog_panel(
    const std::vector<agents::WatchdogProposal>& proposals);
[[nodiscard]] ftxui::Element render_ai_summary_panel(
    const ai::AIAnalysisResult& summary,
    bool ai_enabled);
[[nodiscard]] ftxui::Element render_agents_panel(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<agents::WatchdogProposal>& proposals,
    const ai::AIAnalysisResult& ai_summary,
    bool ai_enabled,
    std::size_t selected_finding);

}
