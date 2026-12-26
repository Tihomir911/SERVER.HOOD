#pragma once

#include "serverhood/agents/agent.hpp"

#include <vector>

namespace serverhood::agents {

class AgentCoordinator {
public:

    void add_agent(const Agent& agent);

    [[nodiscard]] std::vector<AgentFinding> analyze(
        const AgentContext& context) const;

    [[nodiscard]] std::size_t agent_count() const noexcept;

private:
    std::vector<const Agent*> agents_;
};

}
