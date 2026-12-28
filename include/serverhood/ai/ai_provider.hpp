#pragma once

#include "serverhood/agents/agent.hpp"

#include <string>
#include <vector>

namespace serverhood::ai {

[[nodiscard]] bool is_loopback_endpoint(const std::string& endpoint);

struct AIAnalysisResult {
    bool success{false};
    std::string summary;
    std::string error;
};

class AIProvider {
public:
    virtual ~AIProvider() = default;

    [[nodiscard]] virtual AIAnalysisResult summarize(
        const std::vector<agents::AgentFinding>& findings) const = 0;
};

}
