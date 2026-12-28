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
    assert(make_sparkline({}, 8) == "—");
    assert(make_sparkline(samples, 0).empty());
    return 0;
}
