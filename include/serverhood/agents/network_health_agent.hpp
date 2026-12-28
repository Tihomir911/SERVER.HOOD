#pragma once

#include "serverhood/agents/agent.hpp"
#include "serverhood/collectors/network_collector.hpp"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace serverhood::agents {

class NetworkHealthAgent {
public:
    [[nodiscard]] std::vector<AgentFinding> analyze(
        const collectors::NetworkSnapshot& snapshot);

private:
    bool has_previous_sample_{false};
    std::set<std::string> previous_interfaces_;
    std::map<std::string, std::set<std::string>> previous_addresses_;
};

}
