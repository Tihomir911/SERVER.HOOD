#include "serverhood/core/config_loader.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

namespace serverhood::core {
namespace {

using Json = nlohmann::json;

bool read_json_file(
    const std::string& path,
    Json& document,
    std::vector<std::string>& errors) {
    if (path.empty() || !std::filesystem::exists(path)) {
        return false;
    }

    std::ifstream input(path);
    if (!input) {
        errors.emplace_back("Cannot open configuration file: " + path);
        return false;
    }

    try {
        input >> document;
    } catch (const Json::exception& exception) {
        errors.emplace_back(
            "Invalid JSON in " + path + ": " + exception.what());
        return false;
    }

    if (!document.is_object()) {
        errors.emplace_back("Configuration root must be a JSON object: " + path);
        return false;
    }

    return true;
}

template <typename T>
void read_value(
    const Json& document,
    const char* key,
    T& destination,
    const std::string& path,
    std::vector<std::string>& errors) {
    const auto iterator = document.find(key);
    if (iterator == document.end()) {
        return;
    }

    try {
        destination = iterator->get<T>();
    } catch (const Json::exception&) {
        errors.emplace_back(
            "Invalid value for '" + std::string(key) + "' in " + path);
    }
}

}

ConfigLoadResult ConfigLoader::load(
    const std::string& server_config_path,
    const std::string& services_config_path) {
    ConfigLoadResult result;
    Json server_document;
    Json services_document;

    result.server_file_loaded = read_json_file(
        server_config_path, server_document, result.errors);

    if (result.server_file_loaded) {
        long long refresh_interval_ms =
            result.config.refresh_interval.count();
        long long history_samples =
            static_cast<long long>(result.config.history_samples);

        read_value(server_document, "refresh_interval_ms",
                   refresh_interval_ms, server_config_path, result.errors);
        read_value(server_document, "history_samples",
                   history_samples, server_config_path, result.errors);
        read_value(server_document, "network_interface",
                   result.config.network_interface, server_config_path,
                   result.errors);
        read_value(server_document, "discover_mounts",
                   result.config.discover_mounts, server_config_path,
                   result.errors);
        read_value(server_document, "docker_enabled",
                   result.config.docker_enabled, server_config_path,
                   result.errors);
        read_value(server_document, "docker_socket",
                   result.config.docker_socket, server_config_path,
                   result.errors);
        read_value(server_document, "ai_enabled",
                   result.config.ai_enabled, server_config_path,
                   result.errors);
        read_value(server_document, "ai_endpoint",
                   result.config.ai_endpoint, server_config_path,
                   result.errors);
        read_value(server_document, "ai_model",
                   result.config.ai_model, server_config_path,
                   result.errors);
        long long ai_timeout_ms = result.config.ai_timeout.count();
        read_value(server_document, "ai_timeout_ms",
                   ai_timeout_ms, server_config_path, result.errors);
        if (ai_timeout_ms > 0) {
            result.config.ai_timeout =
                std::chrono::milliseconds{ai_timeout_ms};
        }

        if (refresh_interval_ms > 0) {
            result.config.refresh_interval =
                std::chrono::milliseconds{refresh_interval_ms};
        }
        if (history_samples > 0) {
            result.config.history_samples =
                static_cast<std::size_t>(history_samples);
        }

        const auto paths = server_document.find("storage_paths");
        if (paths != server_document.end()) {
            if (paths->is_array()) {
                result.config.storage_paths.clear();
                for (const auto& path : *paths) {
                    if (path.is_string()) {
                        result.config.storage_paths.push_back(
                            path.get<std::string>());
                    } else {
                        result.errors.emplace_back(
                            "Every storage_paths entry must be a string");
                    }
                }
            } else {
                result.errors.emplace_back(
                    "storage_paths must be a JSON array");
            }
        }
    }

    result.services_file_loaded = read_json_file(
        services_config_path, services_document, result.errors);

    if (result.services_file_loaded) {
        const auto services = services_document.find("services");
        if (services == services_document.end() || !services->is_array()) {
            result.errors.emplace_back(
                "The services configuration must contain a services array");
        } else {
            for (const auto& item : *services) {
                if (!item.is_object()) {
                    result.errors.emplace_back(
                        "Every service entry must be a JSON object");
                    continue;
                }

                bool enabled = true;
                read_value(item, "enabled", enabled, services_config_path,
                           result.errors);
                if (!enabled) {
                    continue;
                }

                services::ServiceEndpoint endpoint;
                read_value(item, "name", endpoint.name, services_config_path,
                           result.errors);
                read_value(item, "url", endpoint.url, services_config_path,
                           result.errors);
                long long timeout_ms = endpoint.timeout.count();
                read_value(item, "timeout_ms", timeout_ms,
                           services_config_path, result.errors);
                if (timeout_ms > 0) {
                    endpoint.timeout =
                        std::chrono::milliseconds{timeout_ms};
                }

                result.config.services.push_back(std::move(endpoint));
            }
        }
    }

    const auto validation = validate_config(result.config);
    result.errors.insert(result.errors.end(),
                         validation.errors.begin(), validation.errors.end());
    return result;
}

}
