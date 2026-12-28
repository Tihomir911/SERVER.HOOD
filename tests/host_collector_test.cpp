#include "serverhood/collectors/host_collector.hpp"

#include <cassert>

int main() {
    const serverhood::collectors::LinuxHostCollector collector;
    const auto host = collector.collect();

    assert(!host.hostname.empty());
    assert(!host.username.empty());
    assert(host.uptime_seconds > 0);
    return 0;
}
