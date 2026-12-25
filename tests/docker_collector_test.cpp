#include "serverhood/collectors/docker_collector.hpp"

#include <cassert>
#include <chrono>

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
    return 0;
}
