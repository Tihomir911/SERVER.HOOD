#include "serverhood/collectors/storage_collector.hpp"

#include <utility>
#include <sys/statvfs.h>

#include <limits>

namespace serverhood::collectors {
namespace {

std::uint64_t multiply_saturated(std::uint64_t lhs, std::uint64_t rhs) {
    if (rhs != 0 && lhs > std::numeric_limits<std::uint64_t>::max() / rhs) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    return lhs * rhs;
}

}  // namespace

StorageSnapshot LinuxStorageCollector::collect(
    const std::vector<std::string>& paths) const {
    StorageSnapshot snapshot;

    for (const auto& path : paths) {
        if (path.empty()) {
            snapshot.errors.emplace_back("Storage path cannot be empty");
            continue;
        }

        struct statvfs stats {};
        if (::statvfs(path.c_str(), &stats) != 0) {
            snapshot.errors.emplace_back("Unable to inspect storage path: " + path);
            continue;
        }

        const auto block_size = static_cast<std::uint64_t>(
            stats.f_frsize != 0 ? stats.f_frsize : stats.f_bsize);
        const auto total = multiply_saturated(
            static_cast<std::uint64_t>(stats.f_blocks), block_size);
        const auto available = multiply_saturated(
            static_cast<std::uint64_t>(stats.f_bavail), block_size);
        const auto free_total = multiply_saturated(
            static_cast<std::uint64_t>(stats.f_bfree), block_size);

        StorageMetrics metrics;
        metrics.path = path;
        metrics.total_bytes = total;
        metrics.available_bytes = available;
        metrics.used_bytes = total >= free_total ? total - free_total : 0;
        if (total > 0) {
            metrics.usage_percent =
                (static_cast<double>(metrics.used_bytes) /
                 static_cast<double>(total)) * 100.0;
        }
        snapshot.mounts.push_back(std::move(metrics));
    }

    return snapshot;
}

}  // namespace serverhood::collectors
