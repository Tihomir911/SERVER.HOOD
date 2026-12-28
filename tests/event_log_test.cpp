#include "serverhood/core/event_log.hpp"

#include <nlohmann/json.hpp>

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

int main() {
    using namespace serverhood::agents;
    using namespace serverhood::core;

    const auto directory =
        std::filesystem::temp_directory_path() / "serverhood-event-log-test";
    std::error_code error;
    std::filesystem::remove_all(directory, error);

    const auto log_path = directory / "events.jsonl";
    EventLog log(2, log_path.string());
    const auto now = std::chrono::system_clock::now();

    log.append(EventRecord{
        now, FindingSeverity::warning, "network", "Address changed"});
    log.append(EventRecord{
        now, FindingSeverity::warning, "network", "Address changed"});
    log.append(EventRecord{
        now, FindingSeverity::info, "network", "New address detected"});
    log.append(EventRecord{
        now, FindingSeverity::critical, "storage", "Disk space is low"});

    assert(log.entries().size() == 2);
    assert(log.capacity() == 2);
    assert(std::filesystem::exists(log_path));
    assert(log.persistence_error().empty());

    const auto file_status = std::filesystem::status(log_path);
    const auto permissions = file_status.permissions();
    const auto private_permissions =
        std::filesystem::perms::owner_read |
        std::filesystem::perms::owner_write;
    assert((permissions & std::filesystem::perms::all) == private_permissions);

    std::ifstream input(log_path);
    std::string line;
    std::size_t line_count = 0;
    while (std::getline(input, line)) {
        const auto record = nlohmann::json::parse(line);
        assert(record.contains("timestamp_unix_ms"));
        assert(record.contains("severity"));
        assert(record.contains("source"));
        assert(record.contains("message"));
        ++line_count;
    }

    assert(line_count == 3);
    std::filesystem::remove_all(directory, error);
    return 0;
}
