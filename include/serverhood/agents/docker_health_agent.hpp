#pragma once

#include "serverhood/agents/agent.hpp"
#include "serverhood/collectors/docker_collector.hpp"

#include <vector>

namespace serverhood::agents {

class DockerHealthAgent {
public:
    [[nodiscard]] std::vector<AgentFinding> analyze(
        const collectors::DockerDaemonMetrics& metrics,
        bool monitoring_enabled) const;
};

}  // namespace serverhood::agents
