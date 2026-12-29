#pragma once

#include "serverhood/agents/agent.hpp"
#include "serverhood/collectors/docker_collector.hpp"
#include "serverhood/collectors/host_collector.hpp"
#include "serverhood/collectors/network_collector.hpp"
#include "serverhood/collectors/storage_collector.hpp"

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace serverhood::core {

struct MonitoringSnapshot {
    std::chrono::system_clock::time_point observed_at{
        std::chrono::system_clock::now()};
    collectors::HostMetrics host;
    collectors::SystemSnapshot system;
    collectors::StorageSnapshot storage;
    collectors::NetworkSnapshot network;
    collectors::DockerDaemonMetrics docker;
    bool docker_monitoring_enabled{false};
    std::string docker_socket_path;
    std::vector<services::ServiceProbeResult> services;
    std::vector<agents::AgentFinding> findings;
    std::vector<std::string> registered_agents;
    std::vector<std::string> collection_errors;
};

struct FindingCounts {
    std::size_t info{0};
    std::size_t warning{0};
    std::size_t critical{0};
};

[[nodiscard]] FindingCounts count_findings(
    const std::vector<agents::AgentFinding>& findings) noexcept;

}
