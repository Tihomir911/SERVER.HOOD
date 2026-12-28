#include "serverhood/core/dashboard_controller.hpp"
#include "serverhood/ui/dashboard.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

#include <algorithm>
#include <chrono>
#include <stop_token>
#include <thread>

int main() {
    using namespace std::chrono_literals;
    using ftxui::Event;

    serverhood::core::DashboardController controller;
    controller.refresh();

    auto screen = ftxui::ScreenInteractive::Fullscreen();
    auto renderer = ftxui::Renderer([&] {
        return serverhood::ui::render_dashboard(
            controller.snapshot(), controller.config_errors());
    });

    auto events = ftxui::CatchEvent(renderer, [&](Event event) {
        if (event == Event::Character('q') ||
            event == Event::Character('Q')) {
            screen.Exit();
            return true;
        }

        if (event == Event::Character('r') ||
            event == Event::Character('R') ||
            event == Event::Custom) {
            controller.refresh();
            return true;
        }

        return false;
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

            if (!stop_token.stop_requested()) {
                screen.PostEvent(Event::Custom);
            }
        }
    });

    screen.Loop(events);
    refresh_thread.request_stop();
    return 0;
}
