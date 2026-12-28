#pragma once

#include "serverhood/core/monitoring_config.hpp"

#include <string>
#include <vector>

namespace serverhood::core {

struct ConfigLoadResult {
    MonitoringConfig config;
    std::vector<std::string> errors;
    bool server_file_loaded{false};
    bool services_file_loaded{false};

    [[nodiscard]] bool valid() const noexcept {
        return errors.empty();
    }
};

class ConfigLoader {
public:
    [[nodiscard]] static ConfigLoadResult load(
        const std::string& server_config_path,
        const std::string& services_config_path);
};

}
