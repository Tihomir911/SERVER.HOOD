#pragma once

#include "serverhood/collectors/system_collector.hpp"
#include "serverhood/services/service_probe.hpp"

#include <chrono>
#include <string>
#include <string_view>
#include <vector>

namespace serverhood::agents {

enum class FindingSeverity {
    info,
    warning,
    critical
};

struct AgentFinding {
    std::string id;
    std::string source;
    std::string title;
    std::string description;
    std::string recommendation;
    FindingSeverity severity{FindingSeverity::info};
};

struct AgentContext {
    std::chrono::system_clock::time_point observed_at{
        std::chrono::system_clock::now()};
    collectors::SystemSnapshot system;
    std::vector<services::ServiceProbeResult> service_probes;
};

class Agent {
public:
    virtual ~Agent() = default;

    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
    [[nodiscard]] virtual std::vector<AgentFinding> analyze(
        const AgentContext& context) const = 0;
};

}  // namespace serverhood::agents
