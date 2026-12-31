#include "serverhood/agents/network_health_agent.hpp"

#include <cassert>
#include <string>

int main() {
    using namespace serverhood::agents;
    using namespace serverhood::collectors;

    NetworkHealthAgent agent;

    NetworkSnapshot baseline;
    baseline.interfaces.push_back(NetworkInterfaceMetrics{
        "enp1s0", 100, 200, std::nullopt, std::nullopt});
    baseline.addresses.push_back(NetworkAddressMetrics{
        "enp1s0", "192.0.2.10", "IPv4"});

    baseline.interfaces.push_back(NetworkInterfaceMetrics{
        "veth-test", 10, 20, std::nullopt, std::nullopt, true});
    baseline.addresses.push_back(NetworkAddressMetrics{
        "veth-test", "172.18.0.2", "IPv4", true});

    const auto initial = agent.analyze(baseline);
    assert(initial.empty());

    NetworkSnapshot failed_sample;
    failed_sample.errors.push_back("Unable to read interface counters");
    const auto collection_failure = agent.analyze(failed_sample);
    assert(collection_failure.size() == 1);
    assert(collection_failure.front().id.starts_with(
        "network.collection.error:"));

    NetworkSnapshot changed;
    changed.interfaces.push_back(NetworkInterfaceMetrics{
        "enp1s0", 250, 400, std::nullopt, std::nullopt});
    changed.addresses.push_back(NetworkAddressMetrics{
        "enp1s0", "192.0.2.11", "IPv4"});

    const auto findings = agent.analyze(changed);
    assert(findings.size() == 2);
    assert(findings[0].severity == FindingSeverity::warning);
    assert(findings[1].severity == FindingSeverity::info);

    NetworkSnapshot added;
    added.interfaces.push_back(NetworkInterfaceMetrics{
        "enp2s0", 10, 20, std::nullopt, std::nullopt});
    added.interfaces.push_back(NetworkInterfaceMetrics{
        "enp1s0", 300, 500, std::nullopt, std::nullopt});
    added.addresses.push_back(NetworkAddressMetrics{
        "enp1s0", "192.0.2.11", "IPv4"});
    const auto new_interface = agent.analyze(added);
    assert(new_interface.size() == 1);
    assert(new_interface.front().id == "network.interface.new:enp2s0");

    NetworkSnapshot missing;
    const auto disappeared = agent.analyze(missing);
    assert(disappeared.size() == 1);
    assert(disappeared.front().title.find("disappeared") != std::string::npos);
    return 0;
}
