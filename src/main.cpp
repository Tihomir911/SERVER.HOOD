#include "serverhood/core/dashboard_controller.hpp"
#include "serverhood/ui/clipboard.hpp"
#include "serverhood/ui/dashboard.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <stop_token>
#include <thread>
#include <string>

int main() {
    using namespace std::chrono_literals;
    using ftxui::Event;
    using serverhood::ui::DashboardPage;

    serverhood::core::DashboardController controller;
    controller.refresh();

    auto screen = ftxui::ScreenInteractive::Fullscreen();
    DashboardPage page = DashboardPage::overview;
    std::size_t selected_mount = 0;
    std::size_t selected_address = 0;
    std::size_t selected_finding = 0;
    std::string status_message;
    std::atomic_bool refresh_pending{false};

    auto renderer = ftxui::Renderer([&] {
        return serverhood::ui::render_dashboard(
            controller.snapshot(),
            controller.config_errors(),
            controller.history(),
            controller.event_log(),
            controller.watchdog_proposals(),
            controller.ai_summary(),
            controller.config().ai_enabled,
            page,
            selected_mount,
            selected_address,
            selected_finding,
            status_message);
    });

    screen.TrackMouse(true);

    auto events = ftxui::CatchEvent(renderer, [&](Event event) {
        if (event == Event::Character('q') ||
            event == Event::Character('Q')) {
            screen.Exit();
            return true;
        }

        if (event.is_mouse()) {
            const auto& mouse = event.mouse();
            constexpr int kQuitButtonWidth = 12;
            if (mouse.button == ftxui::Mouse::Left &&
                mouse.motion == ftxui::Mouse::Pressed &&
                mouse.y == screen.dimy() - 2 &&
                mouse.x >= screen.dimx() - kQuitButtonWidth - 1 &&
                mouse.x <= screen.dimx() - 2) {
                screen.Exit();
                return true;
            }

            if (mouse.button == ftxui::Mouse::Left &&
                mouse.motion == ftxui::Mouse::Pressed &&
                mouse.y == 9) {
                static constexpr std::size_t tab_widths[] = {
                    12, 11, 11, 12, 10, 10, 10
                };
                std::size_t tab_left = 1;
                for (std::size_t index = 0; index < 7; ++index) {
                    const auto tab_right = tab_left + tab_widths[index];
                    if (mouse.x >= static_cast<int>(tab_left) &&
                        mouse.x < static_cast<int>(tab_right)) {
                        page = static_cast<DashboardPage>(index);
                        status_message.clear();
                        return true;
                    }
                    tab_left = tab_right;
                }
            }
            return false;
        }

        const bool scheduled_refresh = event == Event::Custom;
        if (event == Event::Character('r') ||
            event == Event::Character('R') ||
            scheduled_refresh) {
            if (scheduled_refresh &&
                !refresh_pending.load(std::memory_order_acquire)) {
                return true;
            }

            refresh_pending.store(true, std::memory_order_release);
            controller.refresh();
            if (!controller.snapshot().storage.mounts.empty()) {
                selected_mount = std::min(
                    selected_mount,
                    controller.snapshot().storage.mounts.size() - 1);
            } else {
                selected_mount = 0;
            }
            if (!controller.snapshot().network.addresses.empty()) {
                selected_address = std::min(
                    selected_address,
                    controller.snapshot().network.addresses.size() - 1);
            } else {
                selected_address = 0;
            }
            if (!controller.snapshot().findings.empty()) {
                selected_finding = std::min(
                    selected_finding,
                    controller.snapshot().findings.size() - 1);
            } else {
                selected_finding = 0;
            }
            refresh_pending.store(false, std::memory_order_release);
            return true;
        }

        if (event == Event::Character('1')) page = DashboardPage::overview;
        else if (event == Event::Character('2')) page = DashboardPage::storage;
        else if (event == Event::Character('3')) page = DashboardPage::network;
        else if (event == Event::Character('4')) page = DashboardPage::services;
        else if (event == Event::Character('5')) page = DashboardPage::docker;
        else if (event == Event::Character('6')) page = DashboardPage::agents;
        else if (event == Event::Character('7')) page = DashboardPage::events;
        else if (event == Event::Character('j') ||
                 event == Event::Character('J')) {
            if (page == DashboardPage::storage &&
                selected_mount + 1 < controller.snapshot().storage.mounts.size()) {
                ++selected_mount;
            } else if (page == DashboardPage::network &&
                       selected_address + 1 <
                           controller.snapshot().network.addresses.size()) {
                ++selected_address;
            } else if (page == DashboardPage::agents &&
                       selected_finding + 1 <
                           controller.snapshot().findings.size()) {
                ++selected_finding;
            }
            return true;
        } else if (event == Event::Character('k') ||
                   event == Event::Character('K')) {
            if (page == DashboardPage::storage && selected_mount > 0) {
                --selected_mount;
            } else if (page == DashboardPage::network &&
                       selected_address > 0) {
                --selected_address;
            } else if (page == DashboardPage::agents &&
                       selected_finding > 0) {
                --selected_finding;
            }
            return true;
        } else if (event == Event::Character('a') ||
                   event == Event::Character('A')) {
            if (page == DashboardPage::agents) {
                const auto result = controller.request_ai_summary();
                status_message = result.success
                    ? "Local AI summary updated."
                    : "Local AI summary failed: " + result.error;
            } else {
                status_message = "Open page 6 (Agents) to request a local AI summary.";
            }
            return true;
        } else if (event == Event::Character('c') ||
                   event == Event::Character('C')) {
            std::string command;
            if (page == DashboardPage::storage &&
                selected_mount < controller.snapshot().storage.mounts.size()) {
                command = serverhood::ui::make_cd_command(
                    controller.snapshot().storage.mounts[selected_mount].path);
            } else if (page == DashboardPage::network &&
                       selected_address <
                           controller.snapshot().network.addresses.size()) {
                command = serverhood::ui::make_ssh_command(
                    controller.snapshot().host.username,
                    controller.snapshot().network.addresses[selected_address].address);
            }

            if (!command.empty() &&
                serverhood::ui::copy_to_terminal_clipboard(command)) {
                status_message =
                    "Clipboard request sent — paste the command in another terminal.";
            } else if (!command.empty()) {
                status_message =
                    "Clipboard unavailable — copy the visible command manually.";
            } else {
                status_message =
                    "Select a mount point or local IP on page 2 or 3 first.";
            }
            return true;
        }

        status_message.clear();
        return event == Event::Character('1') ||
               event == Event::Character('2') ||
               event == Event::Character('3') ||
               event == Event::Character('4') ||
               event == Event::Character('5') ||
               event == Event::Character('6') ||
               event == Event::Character('7');
    });

    std::jthread refresh_thread([&](std::stop_token stop_token) {
        const auto interval = controller.refresh_interval();
        while (!stop_token.stop_requested()) {
            auto remaining = interval;
            while (remaining > 0ms && !stop_token.stop_requested()) {
                const auto step = std::min(remaining, 100ms);
                std::this_thread::sleep_for(step);
                remaining -= step;
            }

            if (!stop_token.stop_requested() &&
                !refresh_pending.exchange(true, std::memory_order_acq_rel)) {
                screen.PostEvent(Event::Custom);
            }
        }
    });

    screen.Loop(events);
    refresh_thread.request_stop();
    return 0;
}
