#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

int main() {
    using namespace ftxui;

    auto screen = ScreenInteractive::Fullscreen();
    auto renderer = Renderer([&] {
        return vbox({
                   text("SERVER.HOOD") | bold,
                   text("Local server monitor — foundation build"),
                   separator(),
                   text("Monitoring modules are being added incrementally."),
                   filler(),
                   text("[Q] Quit"),
               }) |
               border;
    });

    auto events = CatchEvent(renderer, [&](Event event) {
        if (event == Event::Character('q') ||
            event == Event::Character('Q')) {
            screen.Exit();
            return true;
        }
        return false;
    });

    screen.Loop(events);
    return 0;
}
