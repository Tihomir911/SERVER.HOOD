#include "serverhood/collectors/storage_collector.hpp"

#include <mntent.h>
#include <sys/statvfs.h>

#include <algorithm>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace serverhood::collectors {
namespace {

std::uint64_t multiply_saturated(std::uint64_t lhs, std::uint64_t rhs) {
    if (rhs != 0 && lhs > std::numeric_limits<std::uint64_t>::max() / rhs) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    return lhs * rhs;
}

bool is_virtual_filesystem(const std::string& type) {
    static const std::set<std::string> excluded{
        "proc", "sysfs", "devtmpfs", "devpts", "tmpfs", "ramfs",
        "cgroup", "cgroup2", "pstore", "securityfs", "debugfs",
        "tracefs", "configfs", "mqueue", "hugetlbfs", "fusectl",
        "rpc_pipefs", "autofs", "binfmt_misc", "overlay", "squashfs",
        "nsfs"
    };
    return excluded.contains(type);
}

struct MountEntry {
    std::string path;
    std::string source;
    std::string filesystem;
};

std::vector<MountEntry> discover_mount_entries(
    std::vector<std::string>& errors) {
    std::vector<MountEntry> entries;
    FILE* mounts = ::setmntent("/proc/self/mounts", "r");
    if (mounts == nullptr) {
        errors.emplace_back("Unable to read mounted filesystem table /proc/self/mounts");
        return entries;
    }

    std::set<std::string> seen;
    while (const auto* entry = ::getmntent(mounts)) {
        const std::string filesystem = entry->mnt_type != nullptr
            ? entry->mnt_type : "";
        const std::string path = entry->mnt_dir != nullptr
            ? entry->mnt_dir : "";
        const std::string source = entry->mnt_fsname != nullptr
            ? entry->mnt_fsname : "";

        if (path.empty() || is_virtual_filesystem(filesystem) ||
            !seen.insert(path).second) {
            continue;
        }

        entries.push_back(MountEntry{path, source, filesystem});
    }

    ::endmntent(mounts);
    return entries;
}

}

StorageSnapshot LinuxStorageCollector::collect(
    const std::vector<std::string>& paths,
    bool discover_mounts) const {
    StorageSnapshot snapshot;
    std::vector<MountEntry> entries;
    std::set<std::string> seen;

    if (discover_mounts) {
        entries = discover_mount_entries(snapshot.errors);
        for (const auto& entry : entries) {
            seen.insert(entry.path);
        }
    }

    for (const auto& path : paths) {
        if (path.empty()) {
            snapshot.errors.emplace_back("Storage path cannot be empty");
            continue;
        }
        if (seen.insert(path).second) {
            entries.push_back(MountEntry{path, "configured", "unknown"});
        }
    }

    for (const auto& entry : entries) {
        struct statvfs stats {};
        if (::statvfs(entry.path.c_str(), &stats) != 0) {
            snapshot.errors.emplace_back(
                "Unable to inspect storage path: " + entry.path);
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
        metrics.path = entry.path;
        metrics.source = entry.source;
        metrics.filesystem = entry.filesystem;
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

    std::sort(snapshot.mounts.begin(), snapshot.mounts.end(),
              [](const StorageMetrics& left, const StorageMetrics& right) {
                  return left.path < right.path;
              });
    return snapshot;
}

}
