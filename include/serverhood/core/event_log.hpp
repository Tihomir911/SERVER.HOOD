#pragma once

#include "serverhood/agents/agent.hpp"

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace serverhood::core {

struct EventRecord {
    std::chrono::system_clock::time_point recorded_at;
    agents::FindingSeverity severity{agents::FindingSeverity::info};
    std::string source;
    std::string message;
};

class EventLog {
public:
    explicit EventLog(
        std::size_t capacity = 200,
        std::string file_path = "logs/events.jsonl");

    void set_capacity(std::size_t capacity);
    void append(EventRecord event);
    [[nodiscard]] const std::vector<EventRecord>& entries() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;
    [[nodiscard]] const std::string& persistence_error() const noexcept;
    [[nodiscard]] const std::string& file_path() const noexcept;

private:
    void persist(const EventRecord& event);

    std::size_t capacity_;
    std::string file_path_;
    std::string persistence_error_;
    std::vector<EventRecord> entries_;
};

}
