#include "serverhood/services/service_probe.hpp"

#include <cassert>
#include <chrono>
#include <string>

int main() {
    using namespace serverhood::services;

    const HttpServiceProbe probe;

    ServiceEndpoint empty_url{
        .name = "empty-url",
        .url = "",
        .timeout = std::chrono::milliseconds{1000},
    };
    const auto empty_result = probe.probe(empty_url);
    assert(!empty_result.reachable);
    assert(!empty_result.healthy);
    assert(empty_result.error == "Service URL is empty");

    ServiceEndpoint invalid_timeout{
        .name = "invalid-timeout",
        .url = "http://127.0.0.1:8080/health",
        .timeout = std::chrono::milliseconds{0},
    };
    const auto timeout_result = probe.probe(invalid_timeout);
    assert(!timeout_result.reachable);
    assert(!timeout_result.healthy);
    assert(timeout_result.error == "Service timeout must be greater than zero");

    return 0;
}
