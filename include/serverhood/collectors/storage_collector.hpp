#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace serverhood::collectors {

struct StorageMetrics {
    std::string path;
    std::uint64_t total_bytes{0};
    std::uint64_t used_bytes{0};
    std::uint64_t available_bytes{0};
    double usage_percent{0.0};
};

struct StorageSnapshot {
    std::vector<StorageMetrics> mounts;
    std::vector<std::string> errors;
};

class LinuxStorageCollector {
public:
    // Collects filesystem capacity for the supplied mount paths.
    // Invalid or inaccessible paths are reported in errors and do not
    // prevent metrics for other paths from being returned.
    [[nodiscard]] StorageSnapshot collect(
        const std::vector<std::string>& paths) const;
};

}  // namespace serverhood::collectors
