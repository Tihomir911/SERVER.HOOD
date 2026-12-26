#include "serverhood/agents/docker_health_agent.hpp"

#include <cassert>

int main() {
    using namespace serverhood::agents;
    using namespace serverhood::collectors;

    const DockerHealthAgent agent;
    DockerDaemonMetrics unavailable{
        .reachable = false,
        .response = "",
        .error = "Connection refused",
    };

    assert(agent.analyze(unavailable, false).empty());
    const auto findings = agent.analyze(unavailable, true);
    assert(findings.size() == 1);
    assert(findings.front().id == "docker.daemon.unreachable");
    assert(findings.front().severity == FindingSeverity::warning);

    DockerDaemonMetrics healthy{
        .reachable = true,
        .response = "OK",
        .error = "",
    };
    assert(agent.analyze(healthy, true).empty());

    return 0;
}
