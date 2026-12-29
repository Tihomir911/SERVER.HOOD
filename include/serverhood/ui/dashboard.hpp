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

enum class DashboardPage {
    overview,
    storage,
    network,
    services,
    docker,
    agents,
    events
};

[[nodiscard]] ftxui::Element render_dashboard(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<std::string>& config_errors,
    const core::MetricsHistory& history,
    const core::EventLog& event_log,
    const std::vector<agents::WatchdogProposal>& watchdog_proposals,
    const ai::AIAnalysisResult& ai_summary,
    bool ai_enabled,
    DashboardPage page,
    std::size_t selected_mount,
    std::size_t selected_address,
    std::size_t selected_finding,
    const std::string& status_message);

}
