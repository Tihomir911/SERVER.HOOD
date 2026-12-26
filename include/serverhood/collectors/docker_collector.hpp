#pragma once

#include <chrono>
#include <string>

namespace serverhood::collectors {

struct DockerDaemonMetrics {
    bool reachable{false};
    std::string response;
    std::string error;
};

class DockerCollector {
public:

    [[nodiscard]] DockerDaemonMetrics probe(
        const std::string& socket_path = "/var/run/docker.sock",
        std::chrono::milliseconds timeout = std::chrono::milliseconds{1000}) const;
};

}
