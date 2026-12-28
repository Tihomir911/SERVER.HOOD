#pragma once

#include "serverhood/ai/ai_provider.hpp"
#include "serverhood/agents/service_health_agent.hpp"
#include "serverhood/agents/system_health_agent.hpp"
#include "serverhood/agents/watchdog_advisor.hpp"
#include "serverhood/core/config_loader.hpp"
#include "serverhood/core/event_log.hpp"
#include "serverhood/core/metrics_history.hpp"
#include "serverhood/core/monitoring_engine.hpp"

#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace serverhood::core {

class DashboardController {
public:
    DashboardController();

    void add_agent(const agents::Agent& agent);
    void refresh();
    [[nodiscard]] ai::AIAnalysisResult request_ai_summary();

    [[nodiscard]] const MonitoringSnapshot& snapshot() const noexcept;
    [[nodiscard]] const MonitoringConfig& config() const noexcept;
    [[nodiscard]] const std::vector<std::string>& config_errors() const noexcept;
    [[nodiscard]] std::chrono::milliseconds refresh_interval() const noexcept;
    [[nodiscard]] const MetricsHistory& history() const noexcept;
    [[nodiscard]] const EventLog& event_log() const noexcept;
    [[nodiscard]] const ai::AIAnalysisResult& ai_summary() const noexcept;
    [[nodiscard]] const std::vector<agents::WatchdogProposal>&
    watchdog_proposals() const noexcept;

private:
    void record_finding_changes();

    MonitoringConfig config_;
    std::vector<std::string> config_errors_;
    MonitoringEngine engine_;
    agents::SystemHealthAgent system_agent_;
    agents::ServiceHealthAgent service_agent_;
    agents::WatchdogAdvisor watchdog_advisor_;
    MetricsHistory history_;
    EventLog event_log_;
    ai::AIAnalysisResult ai_summary_;
    MonitoringSnapshot snapshot_;
    std::vector<agents::WatchdogProposal> watchdog_proposals_;
    std::unordered_map<std::string, std::string> active_findings_;
    std::set<std::string> active_collection_errors_;
};

}
