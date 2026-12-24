#include "serverhood/collectors/system_collector.hpp"

#include <fstream>
#include <limits>
#include <sstream>
#include <string_view>

namespace serverhood::collectors {
namespace {

constexpr std::uint64_t kKilobyte = 1024;

bool read_cpu_counters(std::uint64_t& total, std::uint64_t& idle) {
    std::ifstream stat_file{"/proc/stat"};
    std::string line;

    if (!stat_file || !std::getline(stat_file, line)) {
        return false;
    }

    std::istringstream input{line};
    std::string label;
    if (!(input >> label) || label != "cpu") {
        return false;
    }

    std::uint64_t user = 0;
    std::uint64_t nice = 0;
    std::uint64_t system = 0;
    std::uint64_t idle_time = 0;
    std::uint64_t iowait = 0;
    std::uint64_t irq = 0;
    std::uint64_t softirq = 0;
    std::uint64_t steal = 0;

    if (!(input >> user >> nice >> system >> idle_time)) {
        return false;
    }

    // Linux may omit trailing counters on some systems.
    input >> iowait >> irq >> softirq >> steal;

    total = user + nice + system + idle_time + iowait +
            irq + softirq + steal;
    idle = idle_time + iowait;
    return true;
}

bool read_memory_value(std::ifstream& input,
                       std::string_view expected_key,
                       std::uint64_t& value_bytes) {
    std::string key;
    std::uint64_t value_kb = 0;
    std::string unit;

    while (input >> key >> value_kb >> unit) {
        if (key == expected_key) {
            if (value_kb >
                std::numeric_limits<std::uint64_t>::max() / kKilobyte) {
                return false;
            }
            value_bytes = value_kb * kKilobyte;
            return true;
        }
    }

    return false;
}

bool read_memory_metrics(MemoryMetrics& metrics) {
    std::ifstream meminfo{"/proc/meminfo"};
    if (!meminfo) {
        return false;
    }

    if (!read_memory_value(meminfo, "MemTotal:", metrics.total_bytes)) {
        return false;
    }

    // Restart from the beginning because the helper consumes the stream.
    meminfo.clear();
    meminfo.seekg(0);
    if (!read_memory_value(meminfo, "MemAvailable:",
                           metrics.available_bytes)) {
        return false;
    }

    if (metrics.total_bytes == 0 ||
        metrics.available_bytes > metrics.total_bytes) {
        return false;
    }

    metrics.used_bytes = metrics.total_bytes - metrics.available_bytes;
    metrics.usage_percent =
        (static_cast<double>(metrics.used_bytes) /
         static_cast<double>(metrics.total_bytes)) * 100.0;

    return true;
}

}  // namespace

std::optional<SystemSnapshot> LinuxSystemCollector::collect(
    std::string* error) {
    const auto set_error = [error](const char* message) {
        if (error != nullptr) {
            *error = message;
        }
    };

    SystemSnapshot snapshot;

    std::uint64_t total_jiffies = 0;
    std::uint64_t idle_jiffies = 0;
    if (!read_cpu_counters(total_jiffies, idle_jiffies)) {
        set_error("Unable to read CPU counters from /proc/stat");
        return std::nullopt;
    }

    if (has_previous_cpu_sample_ &&
        total_jiffies >= previous_total_jiffies_ &&
        idle_jiffies >= previous_idle_jiffies_) {
        const auto total_delta = total_jiffies - previous_total_jiffies_;
        const auto idle_delta = idle_jiffies - previous_idle_jiffies_;

        if (total_delta > 0) {
            const auto busy_delta =
                total_delta > idle_delta ? total_delta - idle_delta : 0;
            snapshot.cpu.usage_percent =
                (static_cast<double>(busy_delta) /
                 static_cast<double>(total_delta)) * 100.0;
        }
    }

    previous_total_jiffies_ = total_jiffies;
    previous_idle_jiffies_ = idle_jiffies;
    has_previous_cpu_sample_ = true;

    if (!read_memory_metrics(snapshot.memory)) {
        set_error("Unable to read memory metrics from /proc/meminfo");
        return std::nullopt;
    }

    if (error != nullptr) {
        error->clear();
    }

    return snapshot;
}

}  // namespace serverhood::collectors
