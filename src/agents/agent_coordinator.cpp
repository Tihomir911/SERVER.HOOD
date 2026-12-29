#include "serverhood/agents/agent_coordinator.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace serverhood::agents {

void AgentCoordinator::add_agent(const Agent& agent) {
    const auto already_registered = std::find_if(
        agents_.begin(), agents_.end(),
        [&agent](const Agent* registered) {
            return registered != nullptr &&
                   registered->name() == agent.name();
        });

    if (already_registered == agents_.end()) {
        agents_.push_back(&agent);
    }
}

std::vector<AgentFinding> AgentCoordinator::analyze(
    const AgentContext& context) const {
    std::vector<AgentFinding> findings;

    for (const Agent* agent : agents_) {
        if (agent == nullptr) {
            continue;
        }

        auto agent_findings = agent->analyze(context);
        findings.insert(findings.end(),
                        agent_findings.begin(),
                        agent_findings.end());
    }

    return findings;
}

std::size_t AgentCoordinator::agent_count() const noexcept {
    return agents_.size();
}

std::vector<std::string> AgentCoordinator::registered_agent_names() const {
    std::vector<std::string> names;
    names.reserve(agents_.size());

    for (const Agent* agent : agents_) {
        if (agent != nullptr) {
            names.emplace_back(agent->name());
        }
    }

    return names;
}

}
