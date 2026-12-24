#include "serverhood/agents/system_health_agent.hpp"

#include <string>
#include <utility>
#include <vector>

namespace serverhood::agents {
namespace {

FindingSeverity severity_for(double value,
                             double warning,
                             double critical) noexcept {
    if (value >= critical) {
        return FindingSeverity::critical;
    }
    if (value >= warning) {
        return FindingSeverity::warning;
    }
    return FindingSeverity::info;
}

const char* severity_label(FindingSeverity severity) noexcept {
    switch (severity) {
        case FindingSeverity::info:
            return "normal";
        case FindingSeverity::warning:
            return "elevated";
        case FindingSeverity::critical:
            return "critical";
    }
    return "unknown";
}

void append_metric_finding(std::vector<AgentFinding>& findings,
                           const std::string& id,
                           const std::string& title,
                           const std::string& metric_name,
                           double value,
                           double warning,
                           double critical,
                           const std::string& recommendation) {
    const auto severity = severity_for(value, warning, critical);
    if (severity == FindingSeverity::info) {
        return;
    }

    findings.push_back(AgentFinding{
        .id = id,
        .source = "system-health",
        .title = title,
        .description = metric_name + " usage is " +
                       std::to_string(value) + "% (" +
                       severity_label(severity) + ").",
        .recommendation = recommendation,
        .severity = severity,
    });
}

}  // namespace

SystemHealthAgent::SystemHealthAgent(
    SystemHealthThresholds thresholds) noexcept
    : thresholds_(std::move(thresholds)) {}

std::string_view SystemHealthAgent::name() const noexcept {
    return "system-health";
}

std::vector<AgentFinding> SystemHealthAgent::analyze(
    const AgentContext& context) const {
    std::vector<AgentFinding> findings;

    if (context.system.cpu.usage_percent.has_value()) {
        append_metric_finding(
            findings,
            "system.cpu.high-usage",
            "High CPU utilization",
            "CPU",
            *context.system.cpu.usage_percent,
            thresholds_.cpu_warning_percent,
            thresholds_.cpu_critical_percent,
            "Inspect the processes consuming CPU and compare usage over time.");
    }

    append_metric_finding(
        findings,
        "system.memory.high-usage",
        "High memory utilization",
        "Memory",
        context.system.memory.usage_percent,
        thresholds_.memory_warning_percent,
        thresholds_.memory_critical_percent,
        "Inspect memory-heavy processes and check whether usage keeps rising.");

    return findings;
}

}  // namespace serverhood::agents
