#include "serverhood/agents/storage_health_agent.hpp"

#include <string>
#include <vector>

namespace serverhood::agents {

StorageHealthAgent::StorageHealthAgent(
    StorageHealthThresholds thresholds) noexcept
    : thresholds_(thresholds) {}

std::vector<AgentFinding> StorageHealthAgent::analyze(
    const collectors::StorageSnapshot& snapshot) const {
    std::vector<AgentFinding> findings;

    for (const auto& mount : snapshot.mounts) {
        if (mount.usage_percent < thresholds_.warning_percent) {
            continue;
        }

        const auto severity = mount.usage_percent >= thresholds_.critical_percent
            ? FindingSeverity::critical
            : FindingSeverity::warning;

        findings.push_back(AgentFinding{
            .id = "storage.high-usage." + mount.path,
            .source = "storage-health",
            .title = "High storage utilization: " + mount.path,
            .description = "Filesystem usage is " +
                std::to_string(mount.usage_percent) + "%.",
            .recommendation =
                "Review large files and retention policies before removing data.",
            .severity = severity,
        });
    }

    for (const auto& error : snapshot.errors) {
        findings.push_back(AgentFinding{
            .id = "storage.collection-error",
            .source = "storage-health",
            .title = "Storage metrics unavailable",
            .description = error,
            .recommendation =
                "Check the configured mount path and monitoring permissions.",
            .severity = FindingSeverity::warning,
        });
    }

    return findings;
}

}  // namespace serverhood::agents
