#pragma once

#include "serverhood/core/monitoring_config.hpp"
#include "serverhood/core/monitoring_snapshot.hpp"

#include "serverhood/agents/agent_coordinator.hpp"
#include "serverhood/agents/network_health_agent.hpp"
#include "serverhood/collectors/docker_collector.hpp"
#include "serverhood/collectors/host_collector.hpp"
#include "serverhood/collectors/network_collector.hpp"
#include "serverhood/collectors/storage_collector.hpp"
#include "serverhood/collectors/system_collector.hpp"
#include "serverhood/services/service_probe.hpp"

namespace serverhood::core {

class MonitoringEngine {
public:
    void add_agent(const agents::Agent& agent);

    [[nodiscard]] MonitoringSnapshot collect(
        const MonitoringConfig& config);

private:
    collectors::LinuxHostCollector host_collector_;
    collectors::LinuxSystemCollector system_collector_;
    collectors::LinuxStorageCollector storage_collector_;
    collectors::LinuxNetworkCollector network_collector_;
    collectors::DockerCollector docker_collector_;
    services::HttpServiceProbe service_probe_;
    agents::AgentCoordinator agent_coordinator_;
    agents::NetworkHealthAgent network_agent_;
};

}
