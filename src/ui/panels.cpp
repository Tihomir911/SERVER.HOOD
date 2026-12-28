#include "serverhood/ui/panels.hpp"

#include "serverhood/ui/formatters.hpp"
#include "serverhood/ui/theme.hpp"

#include <algorithm>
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

}

ftxui::Element render_overview_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (snapshot.system.cpu.usage_percent.has_value()) {
        rows.push_back(metric_line("CPU", *snapshot.system.cpu.usage_percent));
    } else {
        rows.push_back(text("CPU     waiting for second sample") | color(muted_color()));
    }

    rows.push_back(metric_line("MEMORY", snapshot.system.memory.usage_percent));
    rows.push_back(text("RAM " + format_bytes(snapshot.system.memory.used_bytes) +
                        " / " + format_bytes(snapshot.system.memory.total_bytes)));
    return make_panel("SYSTEM OVERVIEW", std::move(rows));
}

ftxui::Element render_storage_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (snapshot.storage.mounts.empty()) {
        rows.push_back(text("No storage metrics available") | color(muted_color()));
    }

    const auto count = std::min<std::size_t>(snapshot.storage.mounts.size(), 4);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& mount = snapshot.storage.mounts[index];
        rows.push_back(text(mount.path + "  " +
                            format_percent(mount.usage_percent)));
        rows.push_back(text("  " + make_meter(mount.usage_percent, 18)) |
                       color(mount.usage_percent >= 90.0
                                 ? critical_color()
                                 : text_color()));
        rows.push_back(text("  " + format_bytes(mount.available_bytes) +
                            " free") | color(muted_color()));
    }

    for (const auto& error : snapshot.storage.errors) {
        rows.push_back(text(error) | color(warning_color()));
    }
    return make_panel("STORAGE", std::move(rows));
}

ftxui::Element render_network_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (snapshot.network.interfaces.empty()) {
        rows.push_back(text("No network interfaces available") |
                       color(muted_color()));
    }

    const auto count = std::min<std::size_t>(
        snapshot.network.interfaces.size(), 4);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& interface = snapshot.network.interfaces[index];
        rows.push_back(text(interface.name) | color(text_color()) | bold);
        rows.push_back(text("  RX  " +
                            format_rate(interface.receive_bytes_per_second)));
        rows.push_back(text("  TX  " +
                            format_rate(interface.transmit_bytes_per_second)));
    }

    for (const auto& error : snapshot.network.errors) {
        rows.push_back(text(error) | color(warning_color()));
    }
    return make_panel("NETWORK TRAFFIC", std::move(rows));
}

ftxui::Element render_services_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (snapshot.services.empty()) {
        rows.push_back(text("No services configured") | color(muted_color()));
    }

    const auto count = std::min<std::size_t>(snapshot.services.size(), 5);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& service = snapshot.services[index];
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
    }

    return make_panel("SERVICE HEALTH", std::move(rows));
}

ftxui::Element render_docker_panel(
    const core::MonitoringSnapshot& snapshot) {
    using namespace ftxui;
    Elements rows;

    if (!snapshot.docker_monitoring_enabled) {
        rows.push_back(text("Monitoring disabled") | color(muted_color()));
    } else if (snapshot.docker.reachable) {
        rows.push_back(text("DAEMON ONLINE") | color(success_color()) | bold);
        rows.push_back(text("Response: " + snapshot.docker.response));
    } else {
        rows.push_back(text("DAEMON UNAVAILABLE") |
                       color(critical_color()) | bold);
        rows.push_back(text(snapshot.docker.error) | color(muted_color()));
    }

    rows.push_back(text("Read-only probe") | color(muted_color()));
    return make_panel("DOCKER", std::move(rows));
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

    const auto count = std::min<std::size_t>(snapshot.findings.size(), 3);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& finding = snapshot.findings[index];
        rows.push_back(text(format_severity(finding.severity) + "  " +
                            finding.title) |
                       color(severity_color(finding.severity)));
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

}
