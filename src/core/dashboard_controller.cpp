#include "serverhood/core/dashboard_controller.hpp"
#include "serverhood/ai/ollama_provider.hpp"

#include <utility>
#include <unordered_map>

namespace serverhood::core {

DashboardController::DashboardController() {
    auto loaded = ConfigLoader::load(
        "config/server.json", "config/services.json");
    config_ = std::move(loaded.config);
    config_errors_ = std::move(loaded.errors);

    engine_.add_agent(system_agent_);
    engine_.add_agent(service_agent_);
    history_.set_capacity(config_.history_samples);
    event_log_.set_capacity(config_.history_samples * 4);
    event_log_.append(EventRecord{
        std::chrono::system_clock::now(),
        agents::FindingSeverity::info,
        "system",
        "SERVER.HOOD monitoring session started"
    });

    for (const auto& error : config_errors_) {
        event_log_.append(EventRecord{
            std::chrono::system_clock::now(),
            agents::FindingSeverity::warning,
            "configuration",
            error
        });
    }
}

void DashboardController::add_agent(const agents::Agent& agent) {
    engine_.add_agent(agent);
}

ai::AIAnalysisResult DashboardController::request_ai_summary() {
    if (!config_.ai_enabled) {
        ai_summary_ = ai::AIAnalysisResult{
            false, {}, "Local AI is disabled in config/server.json"};
        return ai_summary_;
    }

    ai::OllamaProvider provider(ai::OllamaConfig{
        config_.ai_endpoint, config_.ai_model, config_.ai_timeout});
    ai_summary_ = provider.summarize(snapshot_.findings);
    return ai_summary_;
}

void DashboardController::refresh() {
    snapshot_ = engine_.collect(config_);
    watchdog_proposals_ = watchdog_advisor_.analyze(snapshot_);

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

    std::size_t tracked_interfaces = 0;
    for (const auto& interface : snapshot_.network.interfaces) {
        if (interface.virtual_interface || tracked_interfaces >= 4) {
            continue;
        }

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
        ++tracked_interfaces;
    }

    record_finding_changes();
}

void DashboardController::record_finding_changes() {
    std::unordered_map<std::string, std::string> current;
    for (const auto& finding : snapshot_.findings) {
        const auto description = finding.title + ": " + finding.description;
        current.emplace(finding.id, description);

        const auto previous = active_findings_.find(finding.id);
        if (previous == active_findings_.end() ||
            previous->second != description) {
            event_log_.append(EventRecord{
                snapshot_.observed_at,
                finding.severity,
                finding.source,
                description
            });
        }
    }

    for (const auto& previous : active_findings_) {
        if (!current.contains(previous.first)) {
            event_log_.append(EventRecord{
                snapshot_.observed_at,
                agents::FindingSeverity::info,
                "monitoring",
                "Condition cleared: " + previous.second
            });
        }
    }

    std::set<std::string> current_errors(
        snapshot_.collection_errors.begin(),
        snapshot_.collection_errors.end());

    for (const auto& error : current_errors) {
        if (!active_collection_errors_.contains(error)) {
            event_log_.append(EventRecord{
                snapshot_.observed_at,
                agents::FindingSeverity::warning,
                "collector",
                error
            });
        }
    }

    for (const auto& previous_error : active_collection_errors_) {
        if (!current_errors.contains(previous_error)) {
            event_log_.append(EventRecord{
                snapshot_.observed_at,
                agents::FindingSeverity::info,
                "collector",
                "Collection recovered: " + previous_error
            });
        }
    }

    active_collection_errors_ = std::move(current_errors);
    active_findings_ = std::move(current);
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

const EventLog& DashboardController::event_log() const noexcept {
    return event_log_;
}

const ai::AIAnalysisResult& DashboardController::ai_summary() const noexcept {
    return ai_summary_;
}

const std::vector<agents::WatchdogProposal>&
DashboardController::watchdog_proposals() const noexcept {
    return watchdog_proposals_;
}

}
