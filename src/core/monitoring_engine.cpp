#include "serverhood/core/monitoring_engine.hpp"
#include "serverhood/agents/docker_health_agent.hpp"
#include "serverhood/agents/storage_health_agent.hpp"

#include <algorithm>
#include <string_view>
#include <utility>

namespace serverhood::core {

void MonitoringEngine::add_agent(const agents::Agent& agent) {
    agent_coordinator_.add_agent(agent);
}

MonitoringSnapshot MonitoringEngine::collect(const MonitoringConfig& config) {
    MonitoringSnapshot snapshot;
    const auto validation = validate_config(config);
    if (!validation.valid()) {
        snapshot.collection_errors = validation.errors;
        return snapshot;
    }
    snapshot.observed_at = std::chrono::system_clock::now();
    snapshot.host = host_collector_.collect();

    std::string system_error;
    const auto system = system_collector_.collect(&system_error);
    if (system.has_value()) {
        snapshot.system = *system;
    } else {
        snapshot.collection_errors.emplace_back(
            "System metrics unavailable: " + system_error);
    }

    snapshot.storage = storage_collector_.collect(
        config.storage_paths, config.discover_mounts);
    snapshot.network = network_collector_.collect(config.network_interface);

    snapshot.docker_monitoring_enabled = config.docker_enabled;
    snapshot.docker_socket_path = config.docker_socket;
    if (config.docker_enabled) {
        snapshot.docker = docker_collector_.collect(config.docker_socket);
    }

    for (const auto& endpoint : config.services) {
        snapshot.services.push_back(service_probe_.probe(endpoint));
    }

    snapshot.registered_agents = agent_coordinator_.registered_agent_names();
    for (const std::string_view built_in_agent : {
             "storage-health", "network-health", "docker-health"}) {
        const std::string name{built_in_agent};
        if (std::find(snapshot.registered_agents.begin(),
                      snapshot.registered_agents.end(), name) ==
            snapshot.registered_agents.end()) {
            snapshot.registered_agents.push_back(name);
        }
    }

    agents::AgentContext context;
    context.observed_at = snapshot.observed_at;
    context.system = snapshot.system;
    context.service_probes = snapshot.services;
    snapshot.findings = agent_coordinator_.analyze(context);

    const agents::StorageHealthAgent storage_agent;
    auto storage_findings = storage_agent.analyze(snapshot.storage);
    snapshot.findings.insert(snapshot.findings.end(),
                             storage_findings.begin(), storage_findings.end());

    auto network_findings = network_agent_.analyze(snapshot.network);
    snapshot.findings.insert(snapshot.findings.end(),
                             network_findings.begin(), network_findings.end());

    const agents::DockerHealthAgent docker_agent;
    auto docker_findings = docker_agent.analyze(
        snapshot.docker, snapshot.docker_monitoring_enabled);
    snapshot.findings.insert(snapshot.findings.end(),
                             docker_findings.begin(), docker_findings.end());

    return snapshot;
}

}
