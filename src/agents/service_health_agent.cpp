#include "serverhood/agents/service_health_agent.hpp"

#include <string>
#include <utility>
#include <vector>

namespace serverhood::agents {

ServiceHealthAgent::ServiceHealthAgent(
    ServiceHealthThresholds thresholds) noexcept
    : thresholds_(std::move(thresholds)) {}

std::string_view ServiceHealthAgent::name() const noexcept {
    return "service-health";
}

std::vector<AgentFinding> ServiceHealthAgent::analyze(
    const AgentContext& context) const {
    std::vector<AgentFinding> findings;

    for (const auto& probe : context.service_probes) {
        if (!probe.reachable) {
            findings.push_back(AgentFinding{
                .id = "service.unreachable." + probe.name,
                .source = "service-health",
                .title = "Service is unreachable: " + probe.name,
                .description = probe.error.empty()
                    ? "The configured service endpoint did not respond."
                    : "The configured service endpoint did not respond: " +
                          probe.error,
                .recommendation =
                    "Check the service process, endpoint and local network "
                    "configuration. No automatic recovery was attempted.",
                .severity = FindingSeverity::critical,
            });
            continue;
        }

        if (!probe.healthy) {
            findings.push_back(AgentFinding{
                .id = "service.unhealthy." + probe.name,
                .source = "service-health",
                .title = "Service returned an unhealthy status: " + probe.name,
                .description = "HTTP status " +
                    std::to_string(probe.http_status) +
                    " was returned by the service endpoint.",
                .recommendation =
                    "Inspect the service health endpoint and its application "
                    "logs locally.",
                .severity = FindingSeverity::warning,
            });
            continue;
        }

        if (probe.response_time >= thresholds_.slow_response_warning) {
            findings.push_back(AgentFinding{
                .id = "service.slow-response." + probe.name,
                .source = "service-health",
                .title = "Slow service response: " + probe.name,
                .description = "The endpoint responded in " +
                    std::to_string(probe.response_time.count()) +
                    " ms.",
                .recommendation =
                    "Compare response times over several samples before "
                    "investigating load or connectivity.",
                .severity = FindingSeverity::warning,
            });
        }
    }

    return findings;
}

}  // namespace serverhood::agents
