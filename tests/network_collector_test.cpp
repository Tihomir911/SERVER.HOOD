#include "serverhood/collectors/network_collector.hpp"

#include <cassert>

int main() {
    using serverhood::collectors::LinuxNetworkCollector;

    LinuxNetworkCollector collector;
    const auto all_interfaces = collector.collect();
    assert(!all_interfaces.interfaces.empty());

    const auto selected = collector.collect(all_interfaces.interfaces.front().name);
    assert(!selected.interfaces.empty());
    for (const auto& interface : selected.interfaces) {
        assert(interface.name == all_interfaces.interfaces.front().name);
    }

    const auto missing = collector.collect("serverhood-test-interface-does-not-exist");
    assert(missing.interfaces.empty());
    assert(!missing.errors.empty());
    return 0;
}
