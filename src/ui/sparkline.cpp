#include "serverhood/ui/sparkline.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace serverhood::ui {

std::string make_sparkline(
    const std::vector<core::MetricSample>& samples,
    std::size_t width,
    bool zero_based) {
    static constexpr std::array<const char*, 8> levels{
        "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"
    };

    if (samples.empty() || width == 0) {
        return "—";
    }

    const auto begin = samples.size() > width
        ? samples.size() - width : 0;
    double minimum = zero_based ? 0.0 : samples[begin].value;
    double maximum = samples[begin].value;

    for (std::size_t index = begin; index < samples.size(); ++index) {
        minimum = std::min(minimum, samples[index].value);
        maximum = std::max(maximum, samples[index].value);
    }

    std::string graph;
    for (std::size_t index = begin; index < samples.size(); ++index) {
        const double range = maximum - minimum;
        const double normalized = range > 0.0
            ? (samples[index].value - minimum) / range
            : (zero_based ? 0.0 : 0.5);
        const auto level = static_cast<std::size_t>(
            std::clamp(std::lround(normalized * 7.0), 0L, 7L));
        graph += levels[level];
    }
    return graph;
}

}
