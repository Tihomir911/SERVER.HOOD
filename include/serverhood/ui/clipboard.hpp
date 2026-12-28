#pragma once

#include <string>

namespace serverhood::ui {

[[nodiscard]] std::string shell_quote(const std::string& value);
[[nodiscard]] std::string make_cd_command(const std::string& path);
[[nodiscard]] std::string make_ssh_command(
    const std::string& username,
    const std::string& address);
[[nodiscard]] bool copy_to_terminal_clipboard(const std::string& value);

}
