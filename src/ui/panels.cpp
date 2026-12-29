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

    rows.push_back(text("HOST  " + snapshot.host.hostname +
                        "  USER  " + snapshot.host.username) |
                   color(text_color()) | bold);
    const auto cpu = snapshot.system.cpu.usage_percent.has_value()
        ? format_percent(*snapshot.system.cpu.usage_percent) : "n/a";
    rows.push_back(text("CPU  " + cpu + "    MEMORY  " +
                        format_percent(snapshot.system.memory.usage_percent)));
    rows.push_back(text("RAM  " + format_bytes(snapshot.system.memory.used_bytes) +
                        " / " + format_bytes(snapshot.system.memory.total_bytes) +
                        "    UPTIME  " +
                        format_duration(std::chrono::seconds{
                            static_cast<std::chrono::seconds::rep>(
                                snapshot.host.uptime_seconds)})));
    std::string addresses;
    std::size_t shown_addresses = 0;
    for (const auto& address : snapshot.network.addresses) {
        if (address.family != "IPv4" || address.virtual_interface) {
            continue;
        }
        if (!addresses.empty()) {
            addresses += "  ";
        }
        addresses += address.address;
        ++shown_addresses;
        if (shown_addresses >= 2) {
            break;
        }
    }
    if (addresses.empty() && !snapshot.network.addresses.empty()) {
        addresses = snapshot.network.addresses.front().address;
    }
    if (addresses.empty()) {
        addresses = "unavailable";
    }
    rows.push_back(text("LOCAL IP  " + addresses) | color(success_color()));

    return make_panel("HOST OVERVIEW", std::move(rows));
}

ftxui::Element render_storage_panel(
    const core::MonitoringSnapshot& snapshot,
    std::size_t selected_mount) {
    using namespace ftxui;
    Elements rows;

    rows.push_back(text("MOUNT POINTS  |  [J/K] SCROLL  [C] COPY CD COMMAND") |
                   color(muted_color()));
    const auto total = snapshot.storage.mounts.size();
    if (total == 0) {
        rows.push_back(text("No mounted filesystems available") |
                       color(muted_color()));
    } else {
        const auto selected = std::min(selected_mount, total - 1);
        rows.push_back(text("MOUNT " + std::to_string(selected + 1) +
                            " / " + std::to_string(total) +
                            "  |  ALL DETECTED MOUNTS") |
                       color(accent_color()));

        Elements mount_rows;
        mount_rows.reserve(total * 2);
        for (std::size_t index = 0; index < total; ++index) {
            const auto& mount = snapshot.storage.mounts[index];
            const bool is_selected = index == selected;

            const auto usage_color = mount.usage_percent >= 79.0
                ? critical_color()
                : (mount.usage_percent >= 50.0
                    ? warning_color()
                    : success_color());

            auto line = hbox({
                text(std::string(is_selected ? "> " : "  ") +
                     mount.path + "  ") |
                    color(is_selected ? accent_color() : text_color()),
                text(make_meter(mount.usage_percent, 10)) |
                    color(usage_color) | bold,
                text("  " + format_percent(mount.usage_percent)) |
                    color(usage_color) | bold,
                text("  " + format_bytes(mount.available_bytes) + " free") |
                    color(muted_color())
            });
            if (is_selected) {
                line = line | bold | focusPosition(0, 0);
            }
            mount_rows.push_back(std::move(line));
            if (index + 1 < total) {
                mount_rows.push_back(text(""));
            }
        }

        rows.push_back(yframe(vbox(std::move(mount_rows))) | flex);

        const auto& mount = snapshot.storage.mounts[selected];
        rows.push_back(separator());
        rows.push_back(text("SOURCE  " + mount.source +
                            "    FS  " + mount.filesystem) |
                       color(muted_color()));
        rows.push_back(text("TOTAL  " + format_bytes(mount.total_bytes) +
                            "    USED  " + format_bytes(mount.used_bytes) +
                            "    FREE  " + format_bytes(mount.available_bytes)));
        rows.push_back(text("COPY  " + make_cd_command(mount.path)) |
                       color(success_color()));
    }

    for (std::size_t index = 0;
         index < std::min<std::size_t>(snapshot.storage.errors.size(), 2);
         ++index) {
        rows.push_back(text("WARN  " + snapshot.storage.errors[index]) |
                       color(warning_color()));
    }
    return make_panel("MOUNTED STORAGE", std::move(rows));
}
ftxui::Element render_network_panel(
    const core::MonitoringSnapshot& snapshot,
    const core::MetricsHistory& history,
    std::size_t selected_address) {
    using namespace ftxui;
    Elements rows;

    rows.push_back(text("LOCAL ADDRESSES  |  [J/K] SELECT  [C] COPY SSH COMMAND") |
                   color(muted_color()));
    const auto total = snapshot.network.addresses.size();
    if (total == 0) {
        rows.push_back(text("No active local IP addresses detected") |
                       color(warning_color()));
    } else {
        const auto selected = std::min(selected_address, total - 1);
        const auto proposed_start = selected > 2 ? selected - 2 : 0;
        const auto start = total > 5
            ? std::min(proposed_start, total - 5) : 0;
        const auto end = std::min(total, start + 5);

        for (std::size_t index = start; index < end; ++index) {
            const auto& address = snapshot.network.addresses[index];
            const bool is_selected = index == selected;
            auto line = text(std::string(is_selected ? "> " : "  ") +
                             address.interface +
                             (address.virtual_interface ? " [virtual]" : "") +
                             "  " + address.family + "  " + address.address);
            line = is_selected
                ? line | color(accent_color()) | bold
                : line | color(text_color());
            rows.push_back(line);
        }

        const auto& address = snapshot.network.addresses[selected];
        rows.push_back(text("COPY  " + make_ssh_command(
            snapshot.host.username, address.address)) |
            color(success_color()));
    }

    rows.push_back(separator());
    rows.push_back(text("LIVE INTERFACE TRAFFIC  |  RX GREEN  TX RED") |
                   color(accent_color()) | bold);

    std::size_t shown = 0;
    for (const auto& interface : snapshot.network.interfaces) {
        if (interface.virtual_interface || shown >= 3) {
            continue;
        }

        const auto receive = history.samples("network-rx:" + interface.name);
        const auto transmit = history.samples("network-tx:" + interface.name);
        if (shown > 0) {
            rows.push_back(text(""));
        }
        rows.push_back(hbox({
            text(interface.name + "    ") | color(muted_color()) | bold,
            text("RX ") | color(muted_color()),
            text(make_sparkline(receive, 12, true)) |
                color(success_color()) | bold,
            text("  " + format_rate(interface.receive_bytes_per_second)) |
                color(success_color()),
            text("       TX ") | color(muted_color()),
            text(make_sparkline(transmit, 12, true)) |
                color(critical_color()) | bold,
            text("  " + format_rate(interface.transmit_bytes_per_second)) |
                color(critical_color())
        }));
        ++shown;
    }

    if (shown == 0) {
        rows.push_back(text("No physical interface counters available") |
                       color(muted_color()));
    }

    for (std::size_t index = 0;
         index < std::min<std::size_t>(snapshot.network.errors.size(), 2);
         ++index) {
        rows.push_back(text("WARN  " + snapshot.network.errors[index]) |
                       color(warning_color()));
    }
    return make_panel("NETWORK & SSH", std::move(rows));
}
ftxui::Element render_services_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (snapshot.services.empty()) {
        rows.push_back(text("No enabled service probes") | color(muted_color()));
        rows.push_back(paragraph(
            "Edit config/services.json and enable an HTTP/HTTPS health endpoint.") |
                       color(muted_color()));
    }

    const auto count = std::min<std::size_t>(snapshot.services.size(), 8);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& service = snapshot.services[index];
        const bool healthy = service.reachable && service.healthy;
        const auto status_color = !service.reachable
            ? critical_color()
            : (service.healthy ? success_color() : warning_color());
        const auto latency_color =
            service.response_time >= std::chrono::milliseconds{1000}
                ? critical_color()
                : (service.response_time >= std::chrono::milliseconds{250}
                    ? warning_color()
                    : success_color());
        rows.push_back(hbox({
            text(healthy ? "UP  " : "DOWN") |
                color(status_color) | bold,
            text("  " + service.name),
            text("  HTTP " + std::to_string(service.http_status)) |
                color(status_color) | bold,
            text("  " + std::to_string(service.response_time.count()) + " ms") |
                color(latency_color) | bold
        }));
        rows.push_back(text("  URL  " + service.url) |
                       color(muted_color()));
        if (!service.error.empty()) {
            rows.push_back(text("  " + service.error) | color(warning_color()));
        }
    }
    if (snapshot.services.size() > count) {
        rows.push_back(text("... " +
            std::to_string(snapshot.services.size() - count) +
            " more services") | color(muted_color()));
    }

    return make_panel("SERVICE HEALTH", std::move(rows));
}

ftxui::Element render_docker_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    rows.push_back(text("SOCKET  " + snapshot.docker_socket_path) |
                   color(muted_color()));

    if (!snapshot.docker_monitoring_enabled) {
        rows.push_back(text("Monitoring disabled in local configuration") |
                       color(muted_color()));
    } else if (snapshot.docker.reachable) {
        rows.push_back(text("DAEMON ONLINE  |  CONTAINERS: " +
                            std::to_string(snapshot.docker.containers.size())) |
                       color(success_color()) | bold);

        const auto count = std::min<std::size_t>(
            snapshot.docker.containers.size(), 7);
        for (std::size_t index = 0; index < count; ++index) {
            const auto& container = snapshot.docker.containers[index];
            const bool running = container.state == "running";
            rows.push_back(text(std::string(running ? "● " : "○ ") +
                                container.name + "  [" + container.state + "]") |
                           color(running ? success_color() : warning_color()));
            rows.push_back(text("  " + container.image + "  " +
                                container.status) | color(muted_color()));
        }
        if (snapshot.docker.containers.size() > count) {
            rows.push_back(text("... " +
                std::to_string(snapshot.docker.containers.size() - count) +
                " more containers") | color(muted_color()));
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

    const auto count = std::min<std::size_t>(snapshot.findings.size(), 5);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& finding = snapshot.findings[index];
        rows.push_back(text(format_severity(finding.severity) + "  " +
                            finding.title) |
                       color(severity_color(finding.severity)));
        rows.push_back(text("  " + finding.description) |
                       color(muted_color()));
    }
    if (snapshot.findings.size() > count) {
        rows.push_back(text("... " +
            std::to_string(snapshot.findings.size() - count) +
            " more findings") | color(muted_color()));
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
                            format_percent(cpu.back().value))) |
                   color(success_color()) | bold);
    rows.push_back(text(""));
    rows.push_back(text("MEMORY  " + make_sparkline(memory) +
                        (memory.empty() ? "" : "  " +
                            format_percent(memory.back().value))) |
                   color(critical_color()) | bold);
    rows.push_back(text(""));

    std::size_t shown = 0;
    for (const auto& interface : snapshot.network.interfaces) {
        if (interface.virtual_interface || shown >= 2) {
            continue;
        }

        const auto receive = history.samples("network-rx:" + interface.name);
        const auto transmit = history.samples("network-tx:" + interface.name);
        if (!receive.empty() || !transmit.empty()) {
            rows.push_back(hbox({
                text(interface.name + "  ") |
                    color(Color::RGB(100, 160, 235)) | bold,
                text("RX ") | color(muted_color()),
                text(make_sparkline(receive, 16)) |
                    color(success_color()) | bold,
                text("   TX ") | color(muted_color()),
                text(make_sparkline(transmit, 16)) |
                    color(critical_color()) | bold
            }));
            rows.push_back(text(""));
            ++shown;
        }
    }

    return make_panel("LIVE METRIC HISTORY", std::move(rows));
}
ftxui::Element render_events_panel(const core::EventLog& event_log) {
    using namespace ftxui;
    Elements rows;
    const auto& entries = event_log.entries();

    rows.push_back(text("LOCAL FILE  " + event_log.file_path()) |
                   color(muted_color()));
    if (!event_log.persistence_error().empty()) {
        rows.push_back(text("PERSISTENCE WARNING  " +
                            event_log.persistence_error()) |
                       color(warning_color()));
    }

    if (entries.empty()) {
        rows.push_back(text("No events recorded yet") | color(muted_color()));
    }

    const auto begin = entries.size() > 10 ? entries.size() - 10 : 0;
    for (std::size_t index = begin; index < entries.size(); ++index) {
        const auto& entry = entries[index];
        rows.push_back(text(event_time(entry.recorded_at) + "  " +
                            format_severity(entry.severity) + "  " +
                            entry.source + "  " + entry.message) |
                       color(severity_color(entry.severity)));
    }
    return make_panel("RECENT EVENTS", std::move(rows));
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

    const auto count = std::min<std::size_t>(proposals.size(), 4);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& proposal = proposals[index];
        rows.push_back(text(format_severity(proposal.severity) + "  " +
                            proposal.title) |
                       color(severity_color(proposal.severity)));
        rows.push_back(text("  " + proposal.recommendation));
        rows.push_back(text("  USER APPROVAL REQUIRED") |
                       color(warning_color()));
    }
    if (proposals.size() > count) {
        rows.push_back(text("... " +
            std::to_string(proposals.size() - count) +
            " more proposals") | color(muted_color()));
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
    } else if (summary.success) {
        rows.push_back(text("LOCAL OLLAMA SUMMARY") |
                       color(success_color()) | bold);
        std::string text_summary = summary.summary;
        if (text_summary.size() > 420) {
            text_summary.resize(420);
            text_summary += "...";
        }
        rows.push_back(paragraph(text_summary));
    } else if (!summary.error.empty()) {
        rows.push_back(text("AI ANALYSIS UNAVAILABLE: " + summary.error) |
                       color(warning_color()));
    } else {
        rows.push_back(text("AI READY — PRESS A FOR A MANUAL LOCAL SUMMARY") |
                       color(muted_color()));
    }

    return make_panel("OPTIONAL LOCAL AI ANALYSIS", std::move(rows));
}

ftxui::Element render_agents_panel(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<agents::WatchdogProposal>& proposals,
    const ai::AIAnalysisResult& ai_summary,
    bool ai_enabled,
    std::size_t selected_finding) {
    using namespace ftxui;
    Elements rows;
    const auto total_counts = core::count_findings(snapshot.findings);

    auto counts_for_source = [&snapshot](const std::string& source) {
        core::FindingCounts counts;
        for (const auto& finding : snapshot.findings) {
            if (finding.source != source) {
                continue;
            }
            switch (finding.severity) {
                case agents::FindingSeverity::info:
                    ++counts.info;
                    break;
                case agents::FindingSeverity::warning:
                    ++counts.warning;
                    break;
                case agents::FindingSeverity::critical:
                    ++counts.critical;
                    break;
            }
        }
        return counts;
    };

    auto status_for_counts = [](const core::FindingCounts& counts) {
        if (counts.critical > 0) {
            return std::pair<std::string, Color>{
                "CRIT " + std::to_string(counts.critical), critical_color()};
        }
        if (counts.warning > 0) {
            return std::pair<std::string, Color>{
                "WARN " + std::to_string(counts.warning), warning_color()};
        }
        if (counts.info > 0) {
            return std::pair<std::string, Color>{
                "INFO " + std::to_string(counts.info), muted_color()};
        }
        return std::pair<std::string, Color>{"OK", success_color()};
    };

    auto agent_title = [](const std::string& name) {
        if (name == "system-health") return std::string{"SYSTEM"};
        if (name == "service-health") return std::string{"SERVICES"};
        if (name == "storage-health") return std::string{"STORAGE"};
        if (name == "network-health") return std::string{"NETWORK"};
        if (name == "docker-health") return std::string{"DOCKER"};
        return std::string{"AGENT "} + name;
    };

    auto make_agent_tile = [](const std::string& title,
                              const std::string& status,
                              Color status_color,
                              std::size_t finding_count) {
        return vbox({
            text(" " + title + " ") | color(accent_color()) | bold,
            hbox({
                text(" " + status) | color(status_color) | bold,
                text("  " + std::to_string(finding_count) + " findings") |
                    color(muted_color())
            })
        }) | border | color(panel_border_color()) | flex;
    };

    rows.push_back(text("REGISTERED AGENTS  " +
                        std::to_string(snapshot.registered_agents.size()) +
                        "  |  LAST CHECK  " + event_time(snapshot.observed_at)) |
                   color(muted_color()));

    Elements tile_row;
    for (const auto& name : snapshot.registered_agents) {
        const auto counts = counts_for_source(name);
        auto [status, status_color] = status_for_counts(counts);

        const auto finding_count =
            counts.info + counts.warning + counts.critical;

        if (name == "system-health" &&
            std::any_of(snapshot.collection_errors.begin(),
                        snapshot.collection_errors.end(),
                        [](const std::string& error) {
                            return error.starts_with("System metrics unavailable:");
                        })) {
            status = "DATA ERROR";
            status_color = warning_color();
        } else if (name == "service-health" && snapshot.services.empty()) {
            status = "NO TARGETS";
            status_color = muted_color();
        } else if (name == "storage-health" && snapshot.storage.mounts.empty()) {
            status = "NO DATA";
            status_color = warning_color();
        } else if (name == "network-health" &&
                   snapshot.network.interfaces.empty()) {
            status = "NO DATA";
            status_color = warning_color();
        } else if (name == "docker-health" &&
                   !snapshot.docker_monitoring_enabled) {
            status = "DISABLED";
            status_color = muted_color();
        }

        tile_row.push_back(make_agent_tile(
            agent_title(name), status, status_color, finding_count));
        if (tile_row.size() == 3) {
            rows.push_back(hbox(std::move(tile_row)));
            tile_row = Elements{};
        }
    }
    if (!tile_row.empty()) {
        rows.push_back(hbox(std::move(tile_row)));
    }

    rows.push_back(separator());
    rows.push_back(text("LATEST FINDINGS  |  " +
                        std::to_string(snapshot.findings.size()) +
                        " TOTAL  |  [J/K] SCROLL") |
                   color(accent_color()) | bold);
    if (snapshot.findings.empty()) {
        rows.push_back(text("No findings reported by the checks that ran.") |
                       color(success_color()));
    } else {
        const auto selected = std::min(
            selected_finding, snapshot.findings.size() - 1);
        Elements finding_rows;
        finding_rows.reserve(snapshot.findings.size());

        for (std::size_t index = 0; index < snapshot.findings.size(); ++index) {
            const auto& finding = snapshot.findings[index];
            Elements details;
            details.push_back(text(
                std::string(index == selected ? "> " : "  ") +
                format_severity(finding.severity) + "  " + finding.title) |
                color(severity_color(finding.severity)) | bold);
            details.push_back(paragraph("  " + finding.description) |
                              color(muted_color()));
            if (!finding.recommendation.empty()) {
                details.push_back(paragraph("  NEXT: " + finding.recommendation) |
                                  color(text_color()));
            }

            auto item = vbox(std::move(details));
            if (index == selected) {
                item = item | focusPosition(0, 0);
            }
            finding_rows.push_back(std::move(item));
        }

        rows.push_back(yframe(vbox(std::move(finding_rows))) | flex);
    }

    rows.push_back(separator());
    rows.push_back(text("WATCHDOG  ADVISORY ONLY  |  PROPOSALS " +
                        std::to_string(proposals.size()) +
                        "  |  USER APPROVAL REQUIRED") |
                   color(proposals.empty() ? muted_color() : warning_color()));
    const auto proposal_limit = std::min<std::size_t>(proposals.size(), 2);
    for (std::size_t index = 0; index < proposal_limit; ++index) {
        const auto& proposal = proposals[index];
        rows.push_back(text(format_severity(proposal.severity) + "  " +
                            proposal.title) |
                       color(severity_color(proposal.severity)) | bold);
        rows.push_back(paragraph("  " + proposal.recommendation) |
                       color(muted_color()));
        rows.push_back(text("  REVIEW REQUIRED — NO ACTION EXECUTED") |
                       color(warning_color()));
    }
    if (proposals.size() > proposal_limit) {
        rows.push_back(text("... " +
            std::to_string(proposals.size() - proposal_limit) +
            " more proposals") | color(muted_color()));
    }

    if (!ai_enabled) {
        rows.push_back(text("LOCAL AI  DISABLED") | color(muted_color()));
    } else if (ai_summary.success) {
        std::string summary = ai_summary.summary;
        if (summary.size() > 240) {
            summary.resize(240);
            summary += "...";
        }
        rows.push_back(text("LOCAL AI  SUMMARY AVAILABLE") |
                       color(success_color()) | bold);
        rows.push_back(paragraph(summary));
    } else if (!ai_summary.error.empty()) {
        rows.push_back(text("LOCAL AI  ERROR: " + ai_summary.error) |
                       color(warning_color()));
    } else {
        rows.push_back(text("LOCAL AI  READY  |  PRESS A FOR A MANUAL SUMMARY") |
                       color(muted_color()));
    }

    rows.push_back(text("FINDINGS  CRITICAL " + std::to_string(total_counts.critical) +
                        "  |  WARNING " + std::to_string(total_counts.warning) +
                        "  |  INFO " + std::to_string(total_counts.info)) |
                   color(text_color()) | bold);

    return make_panel("AGENT STATUS", std::move(rows));
}




}
