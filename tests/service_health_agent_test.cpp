#include "serverhood/agents/service_health_agent.hpp"

#include <cassert>
#include <chrono>

int main() {
    using namespace serverhood::agents;

    AgentContext context;
    context.service_probes = {
        {
            .name = "offline-example",
            .url = "http://127.0.0.1:8080/health",
            .reachable = false,
            .healthy = false,
            .http_status = 0,
            .response_time = std::chrono::milliseconds{0},
            .error = "Connection refused",
        },
        {
            .name = "degraded-example",
            .url = "http://127.0.0.1:8081/health",
            .reachable = true,
            .healthy = false,
            .http_status = 503,
            .response_time = std::chrono::milliseconds{40},
            .error = "",
        },
        {
            .name = "slow-example",
            .url = "http://127.0.0.1:8082/health",
            .reachable = true,
            .healthy = true,
            .http_status = 200,
            .response_time = std::chrono::milliseconds{1500},
            .error = "",
        },
        {
            .name = "healthy-example",
            .url = "http://127.0.0.1:8083/health",
            .reachable = true,
            .healthy = true,
            .http_status = 200,
            .response_time = std::chrono::milliseconds{50},
            .error = "",
        },
    };

    const ServiceHealthAgent agent;
    const auto findings = agent.analyze(context);

    assert(findings.size() == 3);
    assert(findings[0].severity == FindingSeverity::critical);
    assert(findings[1].severity == FindingSeverity::warning);
    assert(findings[2].severity == FindingSeverity::warning);

    AgentContext boundary_context;
    boundary_context.service_probes.push_back({
        .name = "threshold-example", .url = "http://127.0.0.1/health",
        .reachable = true, .healthy = true, .http_status = 200,
        .response_time = std::chrono::milliseconds{1000}, .error = ""});
    const auto boundary_findings = agent.analyze(boundary_context);
    assert(boundary_findings.size() == 1);
    assert(boundary_findings.front().id == "service.slow-response.threshold-example");

    return 0;
}
