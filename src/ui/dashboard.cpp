#include "serverhood/ui/dashboard.hpp"

#include "serverhood/ui/panels.hpp"
#include "serverhood/ui/theme.hpp"

#include <ftxui/dom/elements.hpp>

#include <array>
#include <string>
#include <utility>

namespace serverhood::ui {
namespace {

using namespace ftxui;

std::string page_name(DashboardPage page) {
    switch (page) {
        case DashboardPage::overview: return "OVERVIEW";
        case DashboardPage::storage: return "STORAGE";
        case DashboardPage::network: return "NETWORK";
        case DashboardPage::services: return "SERVICES";
        case DashboardPage::docker: return "DOCKER";
        case DashboardPage::agents: return "AGENTS";
        case DashboardPage::events: return "EVENTS";
    }
    return "OVERVIEW";
}

Element render_navigation(DashboardPage selected) {
    static constexpr std::array<const char*, 7> labels{
        "1 OVERVIEW", "2 STORAGE", "3 NETWORK", "4 SERVICES",
        "5 DOCKER", "6 AGENTS", "7 EVENTS"
    };

    Elements tabs;
    for (std::size_t index = 0; index < labels.size(); ++index) {
        const auto page = static_cast<DashboardPage>(index);
        auto tab = text(std::string{" "} + labels[index] + " ");
        if (page == selected) {
            tab = tab | color(accent_color()) | bold | inverted;
        } else {
            tab = tab | color(muted_color());
        }
        tabs.push_back(tab);
    }
    return hbox(std::move(tabs));
}

}

ftxui::Element render_dashboard(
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
    const std::string& status_message) {
    using namespace ftxui;

    const auto header = vbox({
        text("███████╗ ███████╗██████╗ ██╗   ██╗███████╗██████╗") |
            color(accent_color()) | bold,
        text("██╔════╝ ██╔════╝██╔══██╗██║   ██║██╔════╝██╔══██╗") |
            color(accent_color()) | bold,
        text("███████╗ █████╗  ██████╔╝██║   ██║█████╗  ██████╔╝") |
            color(accent_color()) | bold,
        text("╚════██║ ██╔══╝  ██╔══██╗╚██╗ ██╔╝██╔══╝  ██╔══██╗") |
            color(accent_color()) | bold,
        text("███████║ ███████╗██║  ██║ ╚████╔╝ ███████╗██║  ██║") |
            color(accent_color()) | bold,
        text("╚══════╝ ╚══════╝╚═╝  ╚═╝  ╚═══╝  ╚══════╝╚═╝  ╚═╝") |
            color(accent_color()) | bold,
        text("SERVER INFRASTRUCTURE AUDIT") |
            color(text_color()) | bold,
    });

    Element content;
    switch (page) {
        case DashboardPage::overview: {
            Elements overview_rows{
                render_overview_panel(snapshot),
                render_history_panel(history, snapshot)
            };
            const bool has_errors =
                !config_errors.empty() ||
                !snapshot.collection_errors.empty() ||
                !snapshot.storage.errors.empty() ||
                !snapshot.network.errors.empty();
            if (has_errors) {
                overview_rows.push_back(
                    render_errors_panel(snapshot, config_errors));
            }
            content = vbox(std::move(overview_rows));
            break;
        }
        case DashboardPage::storage:
            content = render_storage_panel(snapshot, selected_mount);
            break;
        case DashboardPage::network:
            content = render_network_panel(snapshot, history, selected_address);
            break;
        case DashboardPage::services:
            content = render_services_panel(snapshot);
            break;
        case DashboardPage::docker:
            content = render_docker_panel(snapshot);
            break;
        case DashboardPage::agents:
            content = render_agents_panel(
                snapshot, watchdog_proposals, ai_summary, ai_enabled,
                selected_finding);
            break;
        case DashboardPage::events:
            content = render_events_panel(event_log);
            break;
    }

    return vbox({
               header,
               separator(),
               render_navigation(page),
               separator(),
               text(page_name(page) + "  |  HOST " + snapshot.host.hostname) |
                   color(muted_color()),
               content | flex,
               separator(),
               hbox({
                   text(status_message.empty()
                            ? "J/K SELECT  C COPY  A AI  R REFRESH"
                            : status_message) |
                       color(status_message.empty()
                                 ? muted_color()
                                 : success_color()),
                   filler(),
                   text(" [ Q ] QUIT ") |
                       color(critical_color()) | bold | inverted,
               }),
           }) |
           border | color(panel_border_color());
}

}
