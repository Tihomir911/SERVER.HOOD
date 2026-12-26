#pragma once

#include "serverhood/agents/agent.hpp"
#include "serverhood/collectors/storage_collector.hpp"

#include <vector>

namespace serverhood::agents {

struct StorageHealthThresholds {
    double warning_percent{85.0};
    double critical_percent{95.0};
};

class StorageHealthAgent {
public:
    explicit StorageHealthAgent(StorageHealthThresholds thresholds = {}) noexcept;

    [[nodiscard]] std::vector<AgentFinding> analyze(
        const collectors::StorageSnapshot& snapshot) const;

private:
    StorageHealthThresholds thresholds_;
};

}  // namespace serverhood::agents
