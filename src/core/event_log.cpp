#include "serverhood/core/event_log.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fcntl.h>
#include <string>
#include <system_error>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace serverhood::core {
namespace {

constexpr std::uintmax_t maximum_log_size = 2U * 1024U * 1024U;

const char* severity_name(agents::FindingSeverity severity) {
    switch (severity) {
        case agents::FindingSeverity::info:
            return "info";
        case agents::FindingSeverity::warning:
            return "warning";
        case agents::FindingSeverity::critical:
            return "critical";
    }
    return "unknown";
}

bool write_all(int descriptor, const std::string& value) {
    std::size_t written = 0;
    while (written < value.size()) {
        const auto result = ::write(
            descriptor, value.data() + written, value.size() - written);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (result == 0) {
            return false;
        }
        written += static_cast<std::size_t>(result);
    }
    return true;
}

std::string bounded_text(const std::string& value, std::size_t maximum) {
    if (value.size() <= maximum) {
        return value;
    }
    return value.substr(0, maximum) + "...";
}

}

EventLog::EventLog(std::size_t capacity, std::string file_path)
    : capacity_(capacity),
      file_path_(std::move(file_path)) {}

void EventLog::set_capacity(std::size_t capacity) {
    capacity_ = std::max<std::size_t>(1, capacity);
    if (entries_.size() > capacity_) {
        entries_.erase(entries_.begin(),
                       entries_.begin() +
                           static_cast<std::ptrdiff_t>(entries_.size() - capacity_));
    }
}

void EventLog::append(EventRecord event) {
    if (capacity_ == 0) {
        return;
    }
    if (!entries_.empty()) {
        const auto& last = entries_.back();
        if (last.severity == event.severity &&
            last.source == event.source &&
            last.message == event.message) {
            return;
        }
    }

    persist(event);
    entries_.push_back(std::move(event));
    if (entries_.size() > capacity_) {
        entries_.erase(entries_.begin());
    }
}

void EventLog::persist(const EventRecord& event) {
    persistence_error_.clear();
    if (file_path_.empty()) {
        return;
    }

    const std::filesystem::path path{file_path_};
    const auto parent = path.parent_path();
    std::error_code filesystem_error;

    if (!parent.empty()) {
        const auto parent_status =
            std::filesystem::symlink_status(parent, filesystem_error);
        if (!filesystem_error &&
            std::filesystem::is_symlink(parent_status)) {
            persistence_error_ =
                "Event log directory cannot be a symbolic link";
            return;
        }
        filesystem_error.clear();

        std::filesystem::create_directories(parent, filesystem_error);
        if (filesystem_error) {
            persistence_error_ =
                "Unable to create event log directory: " +
                filesystem_error.message();
            return;
        }

        if (::chmod(parent.c_str(), S_IRWXU) != 0) {
            persistence_error_ =
                "Unable to restrict event log directory permissions";
            return;
        }
    }

    const auto file_status =
        std::filesystem::symlink_status(path, filesystem_error);
    if (!filesystem_error && std::filesystem::is_symlink(file_status)) {
        persistence_error_ =
            "Event log file cannot be a symbolic link";
        return;
    }
    filesystem_error.clear();

    const auto timestamp = std::chrono::duration_cast<
        std::chrono::milliseconds>(
            event.recorded_at.time_since_epoch()).count();

    nlohmann::json record{
        {"timestamp_unix_ms", timestamp},
        {"severity", severity_name(event.severity)},
        {"source", bounded_text(event.source, 128)},
        {"message", bounded_text(event.message, 8192)}
    };
    const auto line = record.dump() + "\n";

    std::filesystem::path backup = path;
    backup += ".1";

    const auto current_size = std::filesystem::file_size(path, filesystem_error);
    if (!filesystem_error &&
        current_size > maximum_log_size -
            std::min<std::uintmax_t>(line.size(), maximum_log_size)) {
        std::filesystem::remove(backup, filesystem_error);
        filesystem_error.clear();
        std::filesystem::rename(path, backup, filesystem_error);
        if (filesystem_error) {
            persistence_error_ =
                "Unable to rotate event log: " +
                filesystem_error.message();
            return;
        }
    }

    const int descriptor = ::open(
        path.c_str(),
        O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK,
        S_IRUSR | S_IWUSR);
    if (descriptor < 0) {
        persistence_error_ =
            "Unable to open local event log: " + std::string{std::strerror(errno)};
        return;
    }

    struct stat status {};
    if (::fstat(descriptor, &status) != 0 ||
        !S_ISREG(status.st_mode) ||
        ::fchmod(descriptor, S_IRUSR | S_IWUSR) != 0) {
        persistence_error_ = "Event log is not a regular private file";
        ::close(descriptor);
        return;
    }

    const bool success = write_all(descriptor, line);
    const int saved_errno = errno;
    ::close(descriptor);

    if (!success) {
        persistence_error_ =
            "Unable to write local event log: " +
            std::string{std::strerror(saved_errno)};
    }
}

const std::vector<EventRecord>& EventLog::entries() const noexcept {
    return entries_;
}

std::size_t EventLog::capacity() const noexcept {
    return capacity_;
}

const std::string& EventLog::persistence_error() const noexcept {
    return persistence_error_;
}

const std::string& EventLog::file_path() const noexcept {
    return file_path_;
}

}
