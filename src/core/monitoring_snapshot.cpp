#include "serverhood/core/monitoring_snapshot.hpp"

namespace serverhood::core {

FindingCounts count_findings(
    const std::vector<agents::AgentFinding>& findings) noexcept {
    FindingCounts counts;
    for (const auto& finding : findings) {
        switch (finding.severity) {
            case agents::FindingSeverity::info:
                ++counts.info;
                break;
            case agents::FindingSeverity::warning:
                ++counts.warning;
                break;
            case agents::FindingSeverity::critical:
                ++counts.critical;
                break;
        }
    }
    return counts;
}

}  // namespace serverhood::core
