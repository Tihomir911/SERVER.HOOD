#pragma once

#include "serverhood/agents/service_health_agent.hpp"
#include "serverhood/agents/system_health_agent.hpp"
#include "serverhood/core/config_loader.hpp"
#include "serverhood/core/metrics_history.hpp"
#include "serverhood/core/monitoring_engine.hpp"

namespace serverhood::core {

class DashboardController {
public:
    DashboardController();

    void refresh();

    [[nodiscard]] const MonitoringSnapshot& snapshot() const noexcept;
    [[nodiscard]] const MonitoringConfig& config() const noexcept;
    [[nodiscard]] const std::vector<std::string>& config_errors() const noexcept;
    [[nodiscard]] std::chrono::milliseconds refresh_interval() const noexcept;
    [[nodiscard]] const MetricsHistory& history() const noexcept;

private:
    MonitoringConfig config_;
    std::vector<std::string> config_errors_;
    MonitoringEngine engine_;
    agents::SystemHealthAgent system_agent_;
    agents::ServiceHealthAgent service_agent_;
    MetricsHistory history_;
    MonitoringSnapshot snapshot_;
};

}
