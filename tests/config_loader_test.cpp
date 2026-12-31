#include "serverhood/core/config_loader.hpp"

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

void write_file(const std::filesystem::path& path, const std::string& content) {
    std::ofstream file(path);
    assert(file.good());
    file << content;
    assert(file.good());
}

}  // namespace

int main() {
    const auto directory =
        std::filesystem::temp_directory_path() / "serverhood-config-loader-test";
    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);

    const auto server_path = directory / "server.json";
    const auto services_path = directory / "services.json";

    write_file(
        server_path,
        R"({"refresh_interval_ms":1500,"history_samples":90,)"
        R"("network_interface":"test0","storage_paths":["/","/tmp"],)"
        R"("docker_enabled":false})");

    write_file(
        services_path,
        R"({"services":[{"name":"web","url":"http://127.0.0.1:8080/health",)"
        R"("enabled":true,"timeout_ms":1200},)"
        R"({"name":"disabled","url":"http://127.0.0.1:9000",)"
        R"("enabled":false}]})");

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

    // Malformed JSON must be reported without marking the file as loaded.
    write_file(server_path, R"({"refresh_interval_ms":)");
    const auto malformed = serverhood::core::ConfigLoader::load(
        server_path.string(), services_path.string());
    assert(!malformed.valid());
    assert(!malformed.server_file_loaded);
    assert(!malformed.errors.empty());

    // A valid JSON document with the wrong root type is also rejected.
    write_file(server_path, R"(["not","an","object"])");
    const auto wrong_root = serverhood::core::ConfigLoader::load(
        server_path.string(), services_path.string());
    assert(!wrong_root.valid());
    assert(!wrong_root.server_file_loaded);
    assert(!wrong_root.errors.empty());

    // Incorrect field types are reported while safe defaults remain usable.
    write_file(server_path, R"({"refresh_interval_ms":"fast"})");
    const auto wrong_type = serverhood::core::ConfigLoader::load(
        server_path.string(), services_path.string());
    assert(!wrong_type.valid());
    assert(wrong_type.server_file_loaded);
    assert(wrong_type.config.refresh_interval.count() == 1000);

    // Semantically invalid values are rejected by configuration validation.
    write_file(server_path, R"({"refresh_interval_ms":100})");
    const auto invalid_value = serverhood::core::ConfigLoader::load(
        server_path.string(), services_path.string());
    assert(!invalid_value.valid());
    assert(invalid_value.server_file_loaded);

    // The services document must contain an array of service objects.
    write_file(server_path, R"({})");
    write_file(services_path, R"({"services":"web"})");
    const auto invalid_services = serverhood::core::ConfigLoader::load(
        server_path.string(), services_path.string());
    assert(!invalid_services.valid());
    assert(invalid_services.services_file_loaded);
    assert(!invalid_services.errors.empty());

    std::filesystem::remove_all(directory);
    return 0;
}
