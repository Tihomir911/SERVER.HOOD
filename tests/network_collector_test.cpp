#include "serverhood/collectors/network_collector.hpp"

#include <cassert>

int main() {
    using serverhood::collectors::LinuxNetworkCollector;

    LinuxNetworkCollector collector;
    const auto all_interfaces = collector.collect();
    assert(!all_interfaces.interfaces.empty());

    const auto missing = collector.collect("serverhood-test-interface-does-not-exist");
    assert(missing.interfaces.empty());
    assert(!missing.errors.empty());
    return 0;
}
