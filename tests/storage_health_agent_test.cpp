#include "serverhood/agents/storage_health_agent.hpp"

#include <cassert>

int main() {
    using namespace serverhood::agents;
    using namespace serverhood::collectors;

    StorageSnapshot snapshot;
    snapshot.mounts = {
        {.path = "/", .total_bytes = 100, .used_bytes = 70,
         .available_bytes = 30, .usage_percent = 70.0},
        {.path = "/data", .total_bytes = 100, .used_bytes = 90,
         .available_bytes = 10, .usage_percent = 90.0},
        {.path = "/archive", .total_bytes = 100, .used_bytes = 98,
         .available_bytes = 2, .usage_percent = 98.0},
    };

    const StorageHealthAgent agent;
    const auto findings = agent.analyze(snapshot);
    assert(findings.size() == 2);
    assert(findings[0].severity == FindingSeverity::warning);
    assert(findings[1].severity == FindingSeverity::critical);

    StorageSnapshot boundary_snapshot;
    boundary_snapshot.mounts.push_back({
        .path = "/boundary", .total_bytes = 100, .used_bytes = 85,
        .available_bytes = 15, .usage_percent = 85.0});
    const auto boundary_findings = agent.analyze(boundary_snapshot);
    assert(boundary_findings.size() == 1);
    assert(boundary_findings.front().severity == FindingSeverity::warning);

    snapshot.errors.emplace_back("Mount is inaccessible");
    const auto with_error = agent.analyze(snapshot);
    assert(with_error.size() == 3);
    assert(with_error.back().severity == FindingSeverity::warning);

    return 0;
}
