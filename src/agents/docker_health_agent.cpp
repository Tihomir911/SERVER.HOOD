#include "serverhood/agents/docker_health_agent.hpp"

#include <string>
#include <vector>

namespace serverhood::agents {

std::vector<AgentFinding> DockerHealthAgent::analyze(
    const collectors::DockerDaemonMetrics& metrics,
    bool monitoring_enabled) const {
    if (!monitoring_enabled) {
        return {};
    }

    if (!metrics.reachable) {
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

    if (!metrics.error.empty()) {
        return {{
            .id = "docker.container-list.unavailable",
            .source = "docker-health",
            .title = "Docker container list is unavailable",
            .description =
                "The Docker daemon responded to its ping endpoint, but the "
                "read-only container list request failed: " + metrics.error,
            .recommendation =
                "Check Docker API compatibility, daemon permissions and the "
                "configured socket. No container state was changed.",
            .severity = FindingSeverity::warning,
        }};
    }

    return {};
}

}
