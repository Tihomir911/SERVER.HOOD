#pragma once

#include <cstdint>
#include <string>

namespace serverhood::collectors {

struct HostMetrics {
    std::string hostname;
    std::string username;
    std::uint64_t uptime_seconds{0};
};

class LinuxHostCollector {
public:
    [[nodiscard]] HostMetrics collect() const;
};

}
