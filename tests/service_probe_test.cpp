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

    invalid_timeout.timeout = std::chrono::milliseconds{-5};
    const auto negative_timeout_result = probe.probe(invalid_timeout);
    assert(!negative_timeout_result.reachable);
    assert(negative_timeout_result.error ==
           "Service timeout must be greater than zero");

    // Service probes must never read local files or use non-HTTP protocols.
    ServiceEndpoint local_file{
        .name = "local-file",
        .url = "file:///etc/hostname",
        .timeout = std::chrono::milliseconds{1000},
    };
    const auto file_result = probe.probe(local_file);
    assert(!file_result.reachable);
    assert(!file_result.healthy);
    assert(!file_result.error.empty());

    ServiceEndpoint ftp_endpoint{
        .name = "ftp-endpoint",
        .url = "ftp://127.0.0.1/pub/status",
        .timeout = std::chrono::milliseconds{1000},
    };
    const auto ftp_result = probe.probe(ftp_endpoint);
    assert(!ftp_result.reachable);
    assert(!ftp_result.healthy);
    assert(!ftp_result.error.empty());

    return 0;
}
