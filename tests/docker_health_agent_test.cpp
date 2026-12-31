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

    DockerDaemonMetrics silent_failure{.reachable = false};
    const auto fallback = agent.analyze(silent_failure, true);
    assert(fallback.size() == 1);
    assert(fallback.front().description.find("did not return a successful ping") !=
           std::string::npos);

    DockerDaemonMetrics healthy{
        .reachable = true,
        .response = "OK",
        .error = "",
    };
    assert(agent.analyze(healthy, true).empty());

    DockerDaemonMetrics container_list_failed{
        .reachable = true,
        .response = "OK",
        .error = "HTTP 403",
    };
    const auto list_findings = agent.analyze(container_list_failed, true);
    assert(list_findings.size() == 1);
    assert(list_findings.front().id == "docker.container-list.unavailable");
    assert(list_findings.front().severity == FindingSeverity::warning);

    return 0;
}
