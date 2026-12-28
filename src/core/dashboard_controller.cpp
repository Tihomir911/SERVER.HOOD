#include "serverhood/core/dashboard_controller.hpp"

#include <utility>

namespace serverhood::core {

DashboardController::DashboardController() {
    auto loaded = ConfigLoader::load(
        "config/server.json", "config/services.json");
    config_ = std::move(loaded.config);
    config_errors_ = std::move(loaded.errors);

    engine_.add_agent(system_agent_);
    engine_.add_agent(service_agent_);
    history_.set_capacity(config_.history_samples);
}

void DashboardController::refresh() {
    snapshot_ = engine_.collect(config_);

    const auto timestamp = snapshot_.observed_at;
    if (snapshot_.system.cpu.usage_percent.has_value()) {
        history_.append("cpu", MetricSample{
            timestamp, *snapshot_.system.cpu.usage_percent});
    }
    history_.append("memory", MetricSample{
        timestamp, snapshot_.system.memory.usage_percent});

    for (const auto& mount : snapshot_.storage.mounts) {
        history_.append("storage:" + mount.path,
                        MetricSample{timestamp, mount.usage_percent});
    }

    for (const auto& interface : snapshot_.network.interfaces) {
        if (interface.receive_bytes_per_second.has_value()) {
            history_.append("network-rx:" + interface.name,
                MetricSample{timestamp,
                             *interface.receive_bytes_per_second});
        }
        if (interface.transmit_bytes_per_second.has_value()) {
            history_.append("network-tx:" + interface.name,
                MetricSample{timestamp,
                             *interface.transmit_bytes_per_second});
        }
    }
}

const MonitoringSnapshot& DashboardController::snapshot() const noexcept {
    return snapshot_;
}

const MonitoringConfig& DashboardController::config() const noexcept {
    return config_;
}

const std::vector<std::string>&
DashboardController::config_errors() const noexcept {
    return config_errors_;
}

std::chrono::milliseconds
DashboardController::refresh_interval() const noexcept {
    return config_.refresh_interval;
}

const MetricsHistory& DashboardController::history() const noexcept {
    return history_;
}

}
