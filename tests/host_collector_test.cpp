#include "serverhood/collectors/host_collector.hpp"

#include <cassert>
#include <string>

int main() {
    const serverhood::collectors::LinuxHostCollector collector;
    const auto host = collector.collect();

    assert(!host.hostname.empty());
    assert(!host.username.empty());
    assert(host.uptime_seconds > 0);
    assert(host.hostname.find_first_of("\n\r") == std::string::npos);
    assert(host.username.find_first_of("\n\r") == std::string::npos);
    return 0;
}
