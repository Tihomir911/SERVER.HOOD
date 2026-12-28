#include "serverhood/core/config_loader.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    const auto directory =
        std::filesystem::temp_directory_path() / "serverhood-config-loader-test";
    std::filesystem::create_directories(directory);

    const auto server_path = directory / "server.json";
    const auto services_path = directory / "services.json";

    {
        std::ofstream server_file(server_path);
        server_file
            << R"({"refresh_interval_ms":1500,"history_samples":90,)"
               R"("network_interface":"test0","storage_paths":["/","/tmp"],)"
               R"("docker_enabled":false})";
    }

    {
        std::ofstream services_file(services_path);
        services_file
            << R"({"services":[{"name":"web","url":"http://127.0.0.1:8080/health",)"
               R"("enabled":true,"timeout_ms":1200},)"
               R"({"name":"disabled","url":"http://127.0.0.1:9000",)"
               R"("enabled":false}]})";
    }

    const auto result = serverhood::core::ConfigLoader::load(
        server_path.string(), services_path.string());

    assert(result.valid());
    assert(result.server_file_loaded);
    assert(result.services_file_loaded);
    assert(result.config.refresh_interval.count() == 1500);
    assert(result.config.history_samples == 90);
    assert(result.config.network_interface == "test0");
    assert(result.config.storage_paths.size() == 2);
    assert(result.config.services.size() == 1);
    assert(result.config.services.front().name == "web");
    assert(result.config.services.front().timeout.count() == 1200);

    std::filesystem::remove_all(directory);
    return 0;
}
