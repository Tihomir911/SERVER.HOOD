#pragma once

#include "serverhood/services/service_probe.hpp"

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace serverhood::core {

struct MonitoringConfig {
    std::chrono::milliseconds refresh_interval{1000};
    std::size_t history_samples{60};
    std::vector<std::string> storage_paths{"/"};
    bool discover_mounts{true};
    std::string network_interface;
    bool docker_enabled{false};
    std::string docker_socket{"/var/run/docker.sock"};
    bool ai_enabled{false};
    std::string ai_endpoint{"http://127.0.0.1:11434"};
    std::string ai_model;
    std::chrono::milliseconds ai_timeout{10000};
    std::vector<services::ServiceEndpoint> services;
};

struct ConfigValidation {
    std::vector<std::string> errors;

    [[nodiscard]] bool valid() const noexcept {
        return errors.empty();
    }
};

[[nodiscard]] ConfigValidation validate_config(
    const MonitoringConfig& config);

}
