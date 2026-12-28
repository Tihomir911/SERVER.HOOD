#include "serverhood/collectors/host_collector.hpp"

#include <pwd.h>
#include <sys/types.h>
#include <unistd.h>

#include <fstream>
#include <string>
#include <array>

namespace serverhood::collectors {

HostMetrics LinuxHostCollector::collect() const {
    HostMetrics metrics;

    std::array<char, 256> hostname{};
    if (::gethostname(hostname.data(), hostname.size() - 1) == 0) {
        metrics.hostname = hostname.data();
    } else {
        metrics.hostname = "unknown";
    }

    const auto* account = ::getpwuid(::geteuid());
    metrics.username = account != nullptr && account->pw_name != nullptr
        ? account->pw_name : "user";

    std::ifstream uptime_file{"/proc/uptime"};
    double uptime = 0.0;
    if (uptime_file >> uptime && uptime > 0.0) {
        metrics.uptime_seconds = static_cast<std::uint64_t>(uptime);
    }

    return metrics;
}

}
