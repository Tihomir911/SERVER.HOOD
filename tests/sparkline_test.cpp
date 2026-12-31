#include "serverhood/ui/sparkline.hpp"

#include <cassert>
#include <chrono>
#include <string>
#include <vector>

int main() {
    using serverhood::core::MetricSample;
    using serverhood::ui::make_sparkline;

    const auto now = std::chrono::system_clock::now();
    const std::vector<MetricSample> samples{
        {now, 10.0},
        {now, 25.0},
        {now, 50.0},
        {now, 100.0}
    };

    const auto graph = make_sparkline(samples, 4);
    assert(!graph.empty());
    const auto narrow_graph = make_sparkline(samples, 2);
    assert(narrow_graph.starts_with("▁"));
    assert(narrow_graph.ends_with("█"));
    assert(make_sparkline({}, 8) == "—");
    assert(make_sparkline(samples, 0) == "—");

    const std::vector<MetricSample> idle_traffic{
        {now, 0.0},
        {now, 0.0},
        {now, 0.0}
    };
    assert(make_sparkline(idle_traffic, 3, true) == "▁▁▁");

    const std::vector<MetricSample> increasing_traffic{
        {now, 0.0},
        {now, 50.0},
        {now, 100.0}
    };
    const auto traffic_graph = make_sparkline(increasing_traffic, 3, true);
    assert(traffic_graph.starts_with("▁"));
    assert(traffic_graph.ends_with("█"));
    return 0;
}
