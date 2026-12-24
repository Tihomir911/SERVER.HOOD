#pragma once

#include <chrono>
#include <string>

namespace serverhood::services {

struct ServiceEndpoint {
    std::string name;
    std::string url;
    std::chrono::milliseconds timeout{3000};
};

struct ServiceProbeResult {
    std::string name;
    std::string url;
    bool reachable{false};
    bool healthy{false};
    long http_status{0};
    std::chrono::milliseconds response_time{0};
    std::string error;
};

class HttpServiceProbe {
public:
    [[nodiscard]] ServiceProbeResult probe(
        const ServiceEndpoint& endpoint) const;
};

}  // namespace serverhood::services
