#include "serverhood/agents/system_health_agent.hpp"

#include <cassert>
#include <vector>

int main() {
    using namespace serverhood::agents;

    SystemHealthAgent agent;
    AgentContext context;
    context.system.memory.usage_percent = 96.0;
    context.system.cpu.usage_percent = 90.0;

    const auto findings = agent.analyze(context);
    assert(findings.size() == 2);
    assert(findings[0].id == "system.cpu.high-usage");
    assert(findings[0].severity == FindingSeverity::warning);
    assert(findings[1].id == "system.memory.high-usage");
    assert(findings[1].severity == FindingSeverity::critical);

    AgentContext first_cpu_sample;
    first_cpu_sample.system.cpu.usage_percent.reset();
    first_cpu_sample.system.memory.usage_percent = 20.0;

    const auto no_cpu_finding = agent.analyze(first_cpu_sample);
    assert(no_cpu_finding.empty());

    SystemHealthThresholds custom_thresholds{
        .cpu_warning_percent = 70.0,
        .cpu_critical_percent = 80.0,
        .memory_warning_percent = 75.0,
        .memory_critical_percent = 90.0,
    };
    SystemHealthAgent custom_agent{custom_thresholds};

    AgentContext custom_context;
    custom_context.system.cpu.usage_percent = 82.0;
    custom_context.system.memory.usage_percent = 76.0;

    const auto custom_findings = custom_agent.analyze(custom_context);
    assert(custom_findings.size() == 2);
    assert(custom_findings[0].severity == FindingSeverity::critical);
    assert(custom_findings[1].severity == FindingSeverity::warning);

    AgentContext threshold_context;
    threshold_context.system.cpu.usage_percent = 70.0;
    threshold_context.system.memory.usage_percent = 75.0;
    const auto threshold_findings = custom_agent.analyze(threshold_context);
    assert(threshold_findings.size() == 2);
    assert(threshold_findings[0].severity == FindingSeverity::warning);
    assert(threshold_findings[1].severity == FindingSeverity::warning);

    return 0;
}
