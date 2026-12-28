#include "serverhood/core/monitoring_config.hpp"

#include <algorithm>
#include <set>
#include <string>

namespace serverhood::core {

ConfigValidation validate_config(const MonitoringConfig& config) {
    ConfigValidation result;

    if (config.refresh_interval < std::chrono::milliseconds{250} ||
        config.refresh_interval > std::chrono::minutes{5}) {
        result.errors.emplace_back(
            "Refresh interval must be between 250 ms and 5 minutes");
    }

    if (config.history_samples == 0 || config.history_samples > 86400) {
        result.errors.emplace_back(
            "History sample count must be between 1 and 86400");
    }

    if (config.storage_paths.empty() && !config.discover_mounts) {
        result.errors.emplace_back(
            "At least one storage path is required when mount discovery is disabled");
    }

    if (std::any_of(config.storage_paths.begin(), config.storage_paths.end(),
                    [](const std::string& path) { return path.empty(); })) {
        result.errors.emplace_back("Storage paths cannot contain empty values");
    }

    if (config.docker_enabled && config.docker_socket.empty()) {
        result.errors.emplace_back(
            "Docker socket path cannot be empty when Docker monitoring is enabled");
    }

    if (config.ai_enabled) {
        const bool loopback_endpoint =
            config.ai_endpoint == "http://localhost" ||
            config.ai_endpoint.starts_with("http://localhost:") ||
            config.ai_endpoint == "http://127.0.0.1" ||
            config.ai_endpoint.starts_with("http://127.0.0.1:") ||
            config.ai_endpoint == "http://[::1]" ||
            config.ai_endpoint.starts_with("http://[::1]:");
        if (!loopback_endpoint) {
            result.errors.emplace_back(
                "AI endpoint must use localhost or a loopback IP address");
        }
        if (config.ai_model.empty()) {
            result.errors.emplace_back(
                "A local AI model name is required when AI is enabled");
        }
        if (config.ai_timeout < std::chrono::seconds{1} ||
            config.ai_timeout > std::chrono::minutes{2}) {
            result.errors.emplace_back(
                "AI timeout must be between 1 second and 2 minutes");
        }
    }

    std::set<std::string> service_names;
    for (const auto& service : config.services) {
        if (service.name.empty()) {
            result.errors.emplace_back("Service names cannot be empty");
        } else if (!service_names.insert(service.name).second) {
            result.errors.emplace_back(
                "Service names must be unique: " + service.name);
        }

        const bool supported_protocol =
            service.url.starts_with("http://") ||
            service.url.starts_with("https://");
        if (!supported_protocol) {
            result.errors.emplace_back(
                "Service URL must use HTTP or HTTPS: " + service.name);
        }

        if (service.timeout.count() <= 0) {
            result.errors.emplace_back(
                "Service timeout must be positive: " + service.name);
        }
    }

    return result;
}

}  // namespace serverhood::core
