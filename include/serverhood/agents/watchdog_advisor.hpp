#pragma once

#include "serverhood/core/monitoring_snapshot.hpp"

#include <string>
#include <vector>

namespace serverhood::agents {

struct WatchdogProposal {
    std::string source;
    std::string title;
    std::string recommendation;
    FindingSeverity severity{FindingSeverity::info};
    bool requires_user_approval{true};
};

class WatchdogAdvisor {
public:
    [[nodiscard]] std::vector<WatchdogProposal> analyze(
        const core::MonitoringSnapshot& snapshot) const;
};

}
