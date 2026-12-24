#pragma once

#include "serverhood/agents/agent.hpp"

#include <chrono>

namespace serverhood::agents {

struct ServiceHealthThresholds {
    std::chrono::milliseconds slow_response_warning{1000};
};

class ServiceHealthAgent final : public Agent {
public:
    explicit ServiceHealthAgent(
        ServiceHealthThresholds thresholds = {}) noexcept;

    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] std::vector<AgentFinding> analyze(
        const AgentContext& context) const override;

private:
    ServiceHealthThresholds thresholds_;
};

}  // namespace serverhood::agents
