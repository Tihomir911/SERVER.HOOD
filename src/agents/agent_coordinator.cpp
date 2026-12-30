#include "serverhood/agents/agent_coordinator.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <iterator>
#include <string>
#include <utility>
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

        const std::string agent_name{agent->name()};
        try {
            auto agent_findings = agent->analyze(context);
            findings.insert(findings.end(),
                            std::make_move_iterator(agent_findings.begin()),
                            std::make_move_iterator(agent_findings.end()));
        } catch (const std::exception& exception) {
            findings.push_back(AgentFinding{
                .id = "agent.failure." + agent_name,
                .source = agent_name,
                .title = "Agent analysis failed",
                .description = exception.what(),
                .recommendation =
                    "Review this agent's implementation; other agents "
                    "continued running.",
                .severity = FindingSeverity::warning,
            });
        } catch (...) {
            findings.push_back(AgentFinding{
                .id = "agent.failure." + agent_name,
                .source = agent_name,
                .title = "Agent analysis failed",
                .description = "The agent raised a non-standard exception.",
                .recommendation =
                    "Review this agent's implementation; other agents "
                    "continued running.",
                .severity = FindingSeverity::warning,
            });
        }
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
