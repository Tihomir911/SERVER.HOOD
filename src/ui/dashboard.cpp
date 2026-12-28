#include "serverhood/ui/dashboard.hpp"

#include "serverhood/ui/panels.hpp"
#include "serverhood/ui/theme.hpp"

#include <ftxui/dom/elements.hpp>

namespace serverhood::ui {

ftxui::Element render_dashboard(
    const core::MonitoringSnapshot& snapshot,
    const std::vector<std::string>& config_errors) {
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

    return vbox({
               header,
               separator(),
               hbox({
                   render_overview_panel(snapshot) | flex,
                   render_docker_panel(snapshot) | flex,
               }),
               hbox({
                   render_storage_panel(snapshot) | flex,
                   render_network_panel(snapshot) | flex,
               }),
               hbox({
                   render_services_panel(snapshot) | flex,
                   render_findings_panel(snapshot) | flex,
               }),
               render_errors_panel(snapshot, config_errors),
               separator(),
               text("SERVER.HOOD  |  [Q] QUIT  [R] REFRESH") |
                   color(muted_color()),
           }) |
           border | color(panel_border_color());
}

}
