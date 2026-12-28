#pragma once

#include "serverhood/ai/ai_provider.hpp"

#include <chrono>
#include <string>

namespace serverhood::ai {

struct OllamaConfig {
    std::string endpoint{"http://127.0.0.1:11434"};
    std::string model;
    std::chrono::milliseconds timeout{10000};
};

class OllamaProvider final : public AIProvider {
public:
    explicit OllamaProvider(OllamaConfig config);

    [[nodiscard]] AIAnalysisResult summarize(
        const std::vector<agents::AgentFinding>& findings) const override;

private:
    OllamaConfig config_;
};

}
