#include "serverhood/ui/clipboard.hpp"

#include <array>
#include <cstdio>
#include <string>
#include <string_view>

namespace serverhood::ui {
namespace {

std::string base64_encode(std::string_view input) {
    static constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string encoded;
    encoded.reserve(((input.size() + 2) / 3) * 4);

    for (std::size_t index = 0; index < input.size(); index += 3) {
        const auto first = static_cast<unsigned char>(input[index]);
        const auto second = index + 1 < input.size()
            ? static_cast<unsigned char>(input[index + 1]) : 0U;
        const auto third = index + 2 < input.size()
            ? static_cast<unsigned char>(input[index + 2]) : 0U;

        const unsigned int block =
            (static_cast<unsigned int>(first) << 16U) |
            (static_cast<unsigned int>(second) << 8U) |
            static_cast<unsigned int>(third);

        encoded.push_back(alphabet[(block >> 18U) & 0x3FU]);
        encoded.push_back(alphabet[(block >> 12U) & 0x3FU]);
        encoded.push_back(index + 1 < input.size()
            ? alphabet[(block >> 6U) & 0x3FU] : '=');
        encoded.push_back(index + 2 < input.size()
            ? alphabet[block & 0x3FU] : '=');
    }

    return encoded;
}

}

std::string shell_quote(const std::string& value) {
    std::string quoted{"'"};
    for (const char character : value) {
        if (character == '\'') {
            quoted += "'\\''";
        } else {
            quoted.push_back(character);
        }
    }
    quoted.push_back('\'');
    return quoted;
}

std::string make_cd_command(const std::string& path) {
    return "cd -- " + shell_quote(path);
}

std::string make_ssh_command(
    const std::string& username,
    const std::string& address) {
    if (address.find(':') != std::string::npos) {
        return "ssh -6 " + shell_quote(username + "@" + address);
    }
    return "ssh " + shell_quote(username + "@" + address);
}

bool copy_to_terminal_clipboard(const std::string& value) {
    if (value.empty()) {
        return false;
    }

    const std::string sequence =
        "\033]52;c;" + base64_encode(value) + "\a";
    const auto written = std::fwrite(
        sequence.data(), 1, sequence.size(), stdout);
    std::fflush(stdout);
    return written == sequence.size();
}

}
