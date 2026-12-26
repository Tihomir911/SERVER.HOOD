#include "serverhood/agents/docker_health_agent.hpp"

#include <string>
#include <vector>

namespace serverhood::agents {

std::vector<AgentFinding> DockerHealthAgent::analyze(
    const collectors::DockerDaemonMetrics& metrics,
    bool monitoring_enabled) const {
    if (!monitoring_enabled || metrics.reachable) {
        return {};
    }

    const auto description = metrics.error.empty()
        ? "The Docker daemon did not return a successful ping response."
        : "The Docker daemon probe failed: " + metrics.error;

    return {{
        .id = "docker.daemon.unreachable",
        .source = "docker-health",
        .title = "Docker daemon is unavailable",
        .description = description,
        .recommendation =
            "Check Docker daemon status and socket permissions locally. "
            "No containers or services were changed.",
        .severity = FindingSeverity::warning,
    }};
}

}  // namespace serverhood::agents
