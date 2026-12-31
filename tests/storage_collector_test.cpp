#include "serverhood/collectors/storage_collector.hpp"

#include <cassert>
#include <string>
#include <vector>

int main() {
    using serverhood::collectors::LinuxStorageCollector;

    const LinuxStorageCollector collector;
    const auto snapshot = collector.collect({"/", "/path/that/does/not/exist"}, false);
    assert(snapshot.mounts.size() == 1);
    assert(snapshot.mounts.front().path == "/");
    assert(snapshot.mounts.front().total_bytes > 0);
    assert(snapshot.mounts.front().available_bytes <=
           snapshot.mounts.front().total_bytes);
    assert(snapshot.errors.size() == 1);

    const auto duplicate_paths = collector.collect({"/", "/"}, false);
    assert(duplicate_paths.mounts.size() == 1);

    const auto empty_path = collector.collect({""}, false);
    assert(empty_path.mounts.empty());
    assert(!empty_path.errors.empty());
    return 0;
}
