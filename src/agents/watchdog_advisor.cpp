#include "serverhood/agents/watchdog_advisor.hpp"

namespace serverhood::agents {

std::vector<WatchdogProposal> WatchdogAdvisor::analyze(
    const core::MonitoringSnapshot& snapshot) const {
    std::vector<WatchdogProposal> proposals;
    proposals.reserve(snapshot.findings.size());

    for (const auto& finding : snapshot.findings) {
        if (finding.severity == FindingSeverity::info) {
            continue;
        }

        proposals.push_back(WatchdogProposal{
            finding.source,
            finding.title,
            finding.recommendation.empty()
                ? "Inspect the affected component and choose a recovery action manually."
                : finding.recommendation,
            finding.severity,
            true
        });
    }

    return proposals;
}

}
