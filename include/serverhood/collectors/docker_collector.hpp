#pragma once

#include <chrono>
#include <string>
#include <vector>

namespace serverhood::collectors {

struct DockerContainerMetrics {
    std::string id;
    std::string name;
    std::string image;
    std::string state;
    std::string status;
};

struct DockerDaemonMetrics {
    bool reachable{false};
    std::string response;
    std::string error;
    std::vector<DockerContainerMetrics> containers;
};

class DockerCollector {
public:
    [[nodiscard]] DockerDaemonMetrics probe(
        const std::string& socket_path = "/var/run/docker.sock",
        std::chrono::milliseconds timeout = std::chrono::milliseconds{1000}) const;

    [[nodiscard]] DockerDaemonMetrics collect(
        const std::string& socket_path = "/var/run/docker.sock",
        std::chrono::milliseconds timeout = std::chrono::milliseconds{1500}) const;
};

}
