#include "serverhood/ui/clipboard.hpp"

#include <cassert>
#include <string>

int main() {
    using serverhood::ui::make_cd_command;
    using serverhood::ui::make_ssh_command;
    using serverhood::ui::shell_quote;

    assert(shell_quote("") == "''");
    assert(shell_quote("/mnt/data") == "'/mnt/data'");
    assert(shell_quote("/mnt/user's disk") == "'/mnt/user'\\''s disk'");
    assert(make_cd_command("/mnt/data") == "cd -- '/mnt/data'");
    assert(make_ssh_command("operator", "192.0.2.10") ==
           "ssh 'operator@192.0.2.10'");
    assert(make_ssh_command("operator", "fe80::1%enp1s0") ==
           "ssh -6 'operator@fe80::1%enp1s0'");
    return 0;
}
