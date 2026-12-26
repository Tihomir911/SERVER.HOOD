#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace serverhood::collectors {

struct CpuMetrics {

    std::optional<double> usage_percent;
};

struct MemoryMetrics {
    std::uint64_t total_bytes{0};
    std::uint64_t available_bytes{0};
    std::uint64_t used_bytes{0};
    double usage_percent{0.0};
};

struct SystemSnapshot {
    CpuMetrics cpu;
    MemoryMetrics memory;
};

class LinuxSystemCollector {
public:

    [[nodiscard]] std::optional<SystemSnapshot> collect(
        std::string* error = nullptr);

private:
    std::uint64_t previous_total_jiffies_{0};
    std::uint64_t previous_idle_jiffies_{0};
    bool has_previous_cpu_sample_{false};
};

}
