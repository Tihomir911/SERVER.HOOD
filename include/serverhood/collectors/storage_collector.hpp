#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace serverhood::collectors {

struct StorageMetrics {
    std::string path;
    std::string source;
    std::string filesystem;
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
    [[nodiscard]] StorageSnapshot collect(
        const std::vector<std::string>& paths,
        bool discover_mounts = true) const;
};

}
