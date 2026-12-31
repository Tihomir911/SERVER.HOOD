#include "serverhood/core/metrics_history.hpp"

#include <cassert>
#include <chrono>
#include <limits>

int main() {
    using namespace serverhood::core;

    MetricsHistory history{2};
    const auto now = std::chrono::system_clock::now();

    history.append("cpu", {now, 10.0});
    history.append("cpu", {now + std::chrono::seconds{1}, 20.0});
    history.append("cpu", {now + std::chrono::seconds{2}, 30.0});
    history.append("memory", {now, 40.0});
    history.append("", {now, 99.0});
    history.append("cpu", {now, std::numeric_limits<double>::quiet_NaN()});
    history.append("cpu", {now, std::numeric_limits<double>::infinity()});

    const auto cpu = history.samples("cpu");
    assert(cpu.size() == 2);
    assert(cpu.front().value == 20.0);
    assert(cpu.back().value == 30.0);
    assert(history.metric_count() == 2);

    history.set_capacity(1);
    assert(history.samples("cpu").size() == 1);
    assert(history.samples("memory").size() == 1);
    assert(history.capacity() == 1);
    assert(history.samples("missing").empty());

    return 0;
}
