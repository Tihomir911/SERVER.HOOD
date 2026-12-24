#pragma once

#include "serverhood/agents/agent.hpp"

namespace serverhood::agents {

struct SystemHealthThresholds {
    double cpu_warning_percent{85.0};
    double cpu_critical_percent{95.0};
    double memory_warning_percent{85.0};
    double memory_critical_percent{95.0};
};

class SystemHealthAgent final : public Agent {
public:
    explicit SystemHealthAgent(
        SystemHealthThresholds thresholds = {}) noexcept;

    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] std::vector<AgentFinding> analyze(
        const AgentContext& context) const override;

private:
    SystemHealthThresholds thresholds_;
};

}  // namespace serverhood::agents
