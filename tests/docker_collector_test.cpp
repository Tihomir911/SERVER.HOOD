#include "serverhood/collectors/docker_collector.hpp"

#include <cassert>
#include <chrono>
#include <string>

int main() {
    using serverhood::collectors::DockerCollector;

    const DockerCollector collector;
    const auto empty_socket = collector.probe("");
    assert(!empty_socket.reachable);
    assert(!empty_socket.error.empty());

    const auto invalid_timeout = collector.probe(
        "/var/run/docker.sock", std::chrono::milliseconds{0});
    assert(!invalid_timeout.reachable);
    assert(!invalid_timeout.error.empty());

    const auto negative_timeout = collector.probe(
        "/var/run/docker.sock", std::chrono::milliseconds{-1});
    assert(!negative_timeout.reachable);
    assert(negative_timeout.error == "Docker probe timeout must be positive");

    const auto missing_socket = collector.probe(
        "/tmp/serverhood-test-missing-docker.sock");
    assert(!missing_socket.reachable);
    assert(missing_socket.error.find(
        "/tmp/serverhood-test-missing-docker.sock") != std::string::npos);
    return 0;
}
