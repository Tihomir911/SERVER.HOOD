#include "serverhood/ui/panels.hpp"

#include "serverhood/ui/clipboard.hpp"
#include "serverhood/ui/formatters.hpp"
#include "serverhood/ui/sparkline.hpp"
#include "serverhood/ui/theme.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

namespace serverhood::ui {
namespace {

using namespace ftxui;

Element make_panel(const std::string& title, Elements rows) {
    return vbox({
               text(title) | color(accent_color()) | bold,
               separator(),
               vbox(std::move(rows)),
           }) |
           border | color(panel_border_color());
}

Element metric_line(const std::string& label, double value) {
    const auto meter = make_meter(value);
    return text(label + "  " + format_percent(value) + "  " + meter);
}

Color severity_color(agents::FindingSeverity severity) {
    switch (severity) {
        case agents::FindingSeverity::info:
            return muted_color();
        case agents::FindingSeverity::warning:
            return warning_color();
        case agents::FindingSeverity::critical:
            return critical_color();
    }
    return text_color();
}

std::string event_time(std::chrono::system_clock::time_point value) {
    const auto timestamp = std::chrono::system_clock::to_time_t(value);
    std::tm local_time{};
    if (::localtime_r(&timestamp, &local_time) == nullptr) {
        return "--:--:--";
    }

    std::ostringstream output;
    output << std::put_time(&local_time, "%H:%M:%S");
    return output.str();
}

}

ftxui::Element render_overview_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    rows.push_back(text("HOST  " + snapshot.host.hostname) |
                   color(text_color()) | bold);
    rows.push_back(text("USER  " + snapshot.host.username +
                        "    UPTIME  " +
                        format_duration(std::chrono::seconds{
                            snapshot.host.uptime_seconds})) |
                   color(muted_color()));

    if (snapshot.system.cpu.usage_percent.has_value()) {
        rows.push_back(metric_line("CPU", *snapshot.system.cpu.usage_percent));
    } else {
        rows.push_back(text("CPU     waiting for second sample") |
                       color(muted_color()));
    }

    rows.push_back(metric_line("MEMORY", snapshot.system.memory.usage_percent));
    rows.push_back(text("RAM " + format_bytes(snapshot.system.memory.used_bytes) +
                        " / " + format_bytes(snapshot.system.memory.total_bytes)));

    std::size_t shown = 0;
    for (const auto& address : snapshot.network.addresses) {
        if (shown >= 4) {
            break;
        }
        rows.push_back(text("IP  " + address.interface + "  " +
                            address.address + "  " + address.family) |
                       color(success_color()));
        ++shown;
    }
    if (shown == 0) {
        rows.push_back(text("No active local IP addresses detected") |
                       color(warning_color()));
    }

    return make_panel("HOST OVERVIEW", std::move(rows));
}

ftxui::Element render_storage_panel(
    const core::MonitoringSnapshot& snapshot,
    std::size_t selected_mount) {
    using namespace ftxui;
    Elements rows;

    rows.push_back(text("MOUNT POINTS  |  [J/K] SELECT  [C] COPY CD COMMAND") |
                   color(muted_color()));
    const auto total = snapshot.storage.mounts.size();
    if (total == 0) {
        rows.push_back(text("No mounted filesystems available") |
                       color(muted_color()));
    }

    if (total > 0) {
        const auto selected = std::min(selected_mount, total - 1);
        const auto start = selected > 3 ? selected - 3 : 0;
        const auto end = std::min(total, start + 8);
        rows.push_back(text("MOUNT " + std::to_string(selected + 1) +
                            " / " + std::to_string(total)) |
                       color(accent_color()));

        for (std::size_t index = start; index < end; ++index) {
            const auto& mount = snapshot.storage.mounts[index];
            const bool is_selected = index == selected;
            auto path_line = text(std::string(is_selected ? "> " : "  ") +
                                  mount.path + "  " +
                                  format_percent(mount.usage_percent));
            path_line = is_selected
                ? path_line | color(accent_color()) | bold
                : path_line | color(text_color());
            rows.push_back(path_line);
            rows.push_back(text("   " + mount.source + "  [" +
                                mount.filesystem + "]  " +
                                format_bytes(mount.available_bytes) + " free / " +
                                format_bytes(mount.total_bytes)) |
                           color(muted_color()));
            rows.push_back(text("   " + make_meter(mount.usage_percent, 22)) |
                           color(mount.usage_percent >= 90.0
                                     ? critical_color()
                                     : text_color()));
            if (is_selected) {
                rows.push_back(text("   COPY: " + make_cd_command(mount.path)) |
                               color(success_color()));
            }
        }
        if (end < total) {
            rows.push_back(text("... use J/K to view more mount points") |
                           color(muted_color()));
        }
    }

    for (const auto& error : snapshot.storage.errors) {
        rows.push_back(text("WARN  " + error) | color(warning_color()));
    }
    return make_panel("MOUNTED STORAGE", std::move(rows));
}

ftxui::Element render_network_panel(
    const core::MonitoringSnapshot& snapshot,
    std::size_t selected_address) {
    using namespace ftxui;
    Elements rows;

    rows.push_back(text("LOCAL ADDRESSES  |  [J/K] SELECT  [C] COPY SSH COMMAND") |
                   color(muted_color()));
    const auto total = snapshot.network.addresses.size();
    if (total == 0) {
        rows.push_back(text("No active local IP addresses detected") |
                       color(warning_color()));
    }

    for (std::size_t index = 0; index < total; ++index) {
        const auto& address = snapshot.network.addresses[index];
        const bool selected = index == selected_address;
        auto address_line = text(std::string(selected ? "> " : "  ") +
                                 address.interface + "  " + address.family +
                                 "  " + address.address);
        address_line = selected
            ? address_line | color(accent_color()) | bold
            : address_line | color(text_color());
        rows.push_back(address_line);
        if (selected) {
            rows.push_back(text("   COPY: " + make_ssh_command(
                snapshot.host.username, address.address)) |
                color(success_color()));
        }
    }

    rows.push_back(separator());
    rows.push_back(text("INTERFACE TRAFFIC") | color(accent_color()) | bold);
    for (const auto& interface : snapshot.network.interfaces) {
        rows.push_back(text(interface.name + "  RX " +
                            format_rate(interface.receive_bytes_per_second) +
                            "  TX " +
                            format_rate(interface.transmit_bytes_per_second)));
    }

    for (const auto& error : snapshot.network.errors) {
        rows.push_back(text("WARN  " + error) | color(warning_color()));
    }
    return make_panel("NETWORK & SSH", std::move(rows));
}

ftxui::Element render_services_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (snapshot.services.empty()) {
        rows.push_back(text("No services configured") | color(muted_color()));
    }

    for (const auto& service : snapshot.services) {
        const bool healthy = service.reachable && service.healthy;
        const auto label = healthy ? "UP  " : "DOWN";
        const auto status_color = healthy ? success_color() : critical_color();
        rows.push_back(hbox({
            text(label) | color(status_color) | bold,
            text("  " + service.name),
        }));
        rows.push_back(text("  HTTP " + std::to_string(service.http_status) +
                            "  " +
                            std::to_string(service.response_time.count()) +
                            " ms") | color(muted_color()));
        if (!service.error.empty()) {
            rows.push_back(text("  " + service.error) | color(warning_color()));
        }
        rows.push_back(separator());
    }

    return make_panel("SERVICE HEALTH", std::move(rows));
}

ftxui::Element render_docker_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (!snapshot.docker_monitoring_enabled) {
        rows.push_back(text("Monitoring disabled in local configuration") |
                       color(muted_color()));
    } else if (snapshot.docker.reachable) {
        rows.push_back(text("DAEMON ONLINE") | color(success_color()) | bold);
        rows.push_back(text("Response: " + snapshot.docker.response) |
                       color(muted_color()));
        rows.push_back(text("CONTAINERS: " +
                            std::to_string(snapshot.docker.containers.size())) |
                       color(accent_color()) | bold);

        for (const auto& container : snapshot.docker.containers) {
            const bool running = container.state == "running";
            rows.push_back(text(std::string(running ? "● " : "○ ") +
                                container.name + "  [" + container.state + "]") |
                           color(running ? success_color() : warning_color()));
            rows.push_back(text("  " + container.image + "  " +
                                container.status) | color(muted_color()));
            rows.push_back(text("  ID " + container.id) | color(muted_color()));
        }
        if (!snapshot.docker.error.empty()) {
            rows.push_back(text(snapshot.docker.error) | color(warning_color()));
        }
    } else {
        rows.push_back(text("DAEMON UNAVAILABLE") |
                       color(critical_color()) | bold);
        rows.push_back(text(snapshot.docker.error) | color(muted_color()));
    }

    rows.push_back(text("Read-only Docker API queries") | color(muted_color()));
    return make_panel("DOCKER CONTAINERS", std::move(rows));
}

ftxui::Element render_findings_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;
    const auto counts = core::count_findings(snapshot.findings);

    rows.push_back(text("CRITICAL  " + std::to_string(counts.critical)) |
                   color(critical_color()));
    rows.push_back(text("WARNING   " + std::to_string(counts.warning)) |
                   color(warning_color()));
    rows.push_back(text("INFO      " + std::to_string(counts.info)) |
                   color(muted_color()));

    for (const auto& finding : snapshot.findings) {
        rows.push_back(text(format_severity(finding.severity) + "  " +
                            finding.title) |
                       color(severity_color(finding.severity)));
        rows.push_back(text("  " + finding.description) |
                       color(muted_color()));
        if (!finding.recommendation.empty()) {
            rows.push_back(text("  -> " + finding.recommendation));
        }
    }

    if (snapshot.findings.empty()) {
        rows.push_back(text("No active findings") | color(success_color()));
    }
    return make_panel("AGENT FINDINGS", std::move(rows));
}

ftxui::Element render_errors_panel(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<std::string>& config_errors) {
    using namespace ftxui;
    Elements rows;

    for (const auto& error : config_errors) {
        rows.push_back(text("CONFIG  " + error) | color(critical_color()));
    }
    for (const auto& error : snapshot.collection_errors) {
        rows.push_back(text("COLLECTOR  " + error) | color(warning_color()));
    }

    if (rows.empty()) {
        rows.push_back(text("All configured collectors completed without errors") |
                       color(success_color()));
    }
    return make_panel("DIAGNOSTICS", std::move(rows));
}

ftxui::Element render_history_panel(
    const core::MetricsHistory& history,
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;
    const auto cpu = history.samples("cpu");
    const auto memory = history.samples("memory");

    rows.push_back(text("CPU     " + make_sparkline(cpu) +
                        (cpu.empty() ? "" : "  " +
                            format_percent(cpu.back().value))));
    rows.push_back(text("MEMORY  " + make_sparkline(memory) +
                        (memory.empty() ? "" : "  " +
                            format_percent(memory.back().value))));

    std::size_t shown = 0;
    for (const auto& interface : snapshot.network.interfaces) {
        if (shown >= 4) {
            break;
        }
        const auto rx = history.samples("network-rx:" + interface.name);
        const auto tx = history.samples("network-tx:" + interface.name);
        if (!rx.empty()) {
            rows.push_back(text(interface.name + " RX  " + make_sparkline(rx)));
        }
        if (!tx.empty()) {
            rows.push_back(text(interface.name + " TX  " + make_sparkline(tx)));
        }
        ++shown;
    }

    return make_panel("LIVE METRIC HISTORY", std::move(rows));
}

ftxui::Element render_events_panel(const core::EventLog& event_log) {
    using namespace ftxui;
    Elements rows;
    const auto& entries = event_log.entries();

    if (entries.empty()) {
        rows.push_back(text("No events recorded yet") | color(muted_color()));
    }

    const auto begin = entries.size() > 30 ? entries.size() - 30 : 0;
    for (std::size_t index = begin; index < entries.size(); ++index) {
        const auto& entry = entries[index];
        rows.push_back(text(event_time(entry.recorded_at) + "  " +
                            format_severity(entry.severity) + "  " +
                            entry.source) |
                       color(severity_color(entry.severity)));
        rows.push_back(text("  " + entry.message));
    }
    return make_panel("LOCAL EVENT LOG", std::move(rows));
}

ftxui::Element render_watchdog_panel(
    const std::vector<agents::WatchdogProposal>& proposals) {
    using namespace ftxui;
    Elements rows;

    rows.push_back(text("WATCHDOG IS ADVISORY ONLY — NO COMMANDS ARE EXECUTED") |
                   color(warning_color()) | bold);
    if (proposals.empty()) {
        rows.push_back(text("No recovery recommendations at this time") |
                       color(success_color()));
    }

    for (const auto& proposal : proposals) {
        rows.push_back(text(format_severity(proposal.severity) + "  " +
                            proposal.title) |
                       color(severity_color(proposal.severity)));
        rows.push_back(text("  " + proposal.recommendation));
        rows.push_back(text("  USER APPROVAL REQUIRED") |
                       color(warning_color()));
        rows.push_back(separator());
    }
    return make_panel("WATCHDOG PROPOSALS", std::move(rows));
}


ftxui::Element render_ai_summary_panel(
    const ai::AIAnalysisResult& summary,
    bool ai_enabled) {
    using namespace ftxui;
    Elements rows;

    if (!ai_enabled) {
        rows.push_back(text("Local AI is disabled in config/server.json") |
                       color(muted_color()));
        rows.push_back(text("Set ai_enabled=true and choose an installed local model.") |
                       color(muted_color()));
    } else if (summary.success) {
        rows.push_back(text("LOCAL OLLAMA SUMMARY") |
                       color(success_color()) | bold);
        rows.push_back(paragraph(summary.summary));
    } else if (!summary.error.empty()) {
        rows.push_back(text("AI ANALYSIS UNAVAILABLE") |
                       color(warning_color()) | bold);
        rows.push_back(text(summary.error));
    } else {
        rows.push_back(text("Press A to request a local summary of current findings.") |
                       color(muted_color()));
        rows.push_back(text("Only loopback Ollama endpoints are accepted.") |
                       color(muted_color()));
    }

    return make_panel("OPTIONAL LOCAL AI ANALYSIS", std::move(rows));
}


}
