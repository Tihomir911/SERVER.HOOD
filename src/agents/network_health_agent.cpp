#include "serverhood/agents/network_health_agent.hpp"

#include <utility>

namespace serverhood::agents {

std::vector<AgentFinding> NetworkHealthAgent::analyze(
    const collectors::NetworkSnapshot& snapshot) {
    std::vector<AgentFinding> findings;
    std::set<std::string> current_interfaces;
    std::map<std::string, std::set<std::string>> current_addresses;

    for (const auto& interface : snapshot.interfaces) {
        if (interface.name != "lo" && !interface.virtual_interface) {
            current_interfaces.insert(interface.name);
        }
    }

    for (const auto& address : snapshot.addresses) {
        if (address.virtual_interface) {
            continue;
        }
        current_addresses[address.interface].insert(
            address.family + ":" + address.address);
    }

    const bool sample_valid = snapshot.errors.empty();

    if (has_previous_sample_ && sample_valid) {
        for (const auto& previous : previous_interfaces_) {
            if (!current_interfaces.contains(previous)) {
                findings.push_back(AgentFinding{
                    "network.interface.missing:" + previous,
                    "network-health",
                    "Network interface disappeared: " + previous,
                    "The interface was present in the previous sample but is "
                    "missing from the current network counters.",
                    "Check the physical link, cable, driver and interface state "
                    "manually. SERVER.HOOD has not changed network settings.",
                    FindingSeverity::warning
                });
            }
        }

        for (const auto& current : current_interfaces) {
            if (!previous_interfaces_.contains(current)) {
                findings.push_back(AgentFinding{
                    "network.interface.new:" + current,
                    "network-health",
                    "New network interface detected: " + current,
                    "A network interface appeared since the previous sample.",
                    "Review the interface and its routes if this change was "
                    "unexpected.",
                    FindingSeverity::info
                });
            }
        }

        for (const auto& previous : previous_addresses_) {
            if (!current_interfaces.contains(previous.first)) {
                continue;
            }

            const auto current = current_addresses.find(previous.first);
            const std::set<std::string> empty;
            const auto& current_set = current == current_addresses.end()
                ? empty : current->second;

            for (const auto& old_address : previous.second) {
                if (!current_set.contains(old_address)) {
                    findings.push_back(AgentFinding{
                        "network.address.removed:" + previous.first + ":" +
                            old_address,
                        "network-health",
                        "Local IP address changed on " + previous.first,
                        "The address " + old_address +
                            " is no longer assigned to the interface.",
                        "Review DHCP leases, address configuration and routing "
                        "manually. No network changes were made.",
                        FindingSeverity::warning
                    });
                }
            }

            for (const auto& new_address : current_set) {
                if (!previous.second.contains(new_address)) {
                    findings.push_back(AgentFinding{
                        "network.address.added:" + previous.first + ":" +
                            new_address,
                        "network-health",
                        "Local IP address appeared on " + previous.first,
                        "A new local address was detected: " + new_address,
                        "Use the displayed active address when connecting, after "
                        "confirming that it is the intended network.",
                        FindingSeverity::info
                    });
                }
            }
        }
    }

    for (const auto& error : snapshot.errors) {
        findings.push_back(AgentFinding{
            "network.collection.error:" + error,
            "network-health",
            "Network collection reported an error",
            error,
            "Check local permissions and the availability of Linux network "
            "interfaces.",
            FindingSeverity::warning
        });
    }

    if (sample_valid) {
        previous_interfaces_ = std::move(current_interfaces);
        previous_addresses_ = std::move(current_addresses);
        has_previous_sample_ = true;
    }
    return findings;
}

}
