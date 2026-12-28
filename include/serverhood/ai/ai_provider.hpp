#pragma once

#include "serverhood/agents/agent.hpp"

#include <string>
#include <vector>

namespace serverhood::ai {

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
