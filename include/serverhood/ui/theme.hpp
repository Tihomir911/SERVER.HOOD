#pragma once

#include <ftxui/dom/elements.hpp>

namespace serverhood::ui {

inline ftxui::Color accent_color() {
    return ftxui::Color::RGB(190, 48, 76);
}

inline ftxui::Color muted_color() {
    return ftxui::Color::RGB(145, 145, 155);
}

inline ftxui::Color success_color() {
    return ftxui::Color::RGB(105, 190, 130);
}

inline ftxui::Color warning_color() {
    return ftxui::Color::RGB(225, 175, 75);
}

inline ftxui::Color critical_color() {
    return ftxui::Color::RGB(235, 80, 85);
}

inline ftxui::Color text_color() {
    return ftxui::Color::RGB(230, 230, 235);
}

inline ftxui::Color panel_border_color() {
    return ftxui::Color::RGB(100, 54, 65);
}

}
