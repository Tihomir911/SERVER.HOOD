#include "serverhood/core/metrics_history.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace serverhood::core {

MetricsHistory::MetricsHistory(std::size_t capacity)
    : capacity_(std::max<std::size_t>(capacity, 1)) {}

void MetricsHistory::set_capacity(std::size_t capacity) {
    capacity_ = std::max<std::size_t>(capacity, 1);
    for (auto& [name, values] : samples_) {
        (void)name;
        while (values.size() > capacity_) {
            values.pop_front();
        }
    }
}

void MetricsHistory::append(const std::string& metric, MetricSample sample) {
    if (metric.empty() || !std::isfinite(sample.value)) {
        return;
    }

    auto& values = samples_[metric];
    values.push_back(std::move(sample));
    while (values.size() > capacity_) {
        values.pop_front();
    }
}

std::vector<MetricSample> MetricsHistory::samples(
    const std::string& metric) const {
    const auto found = samples_.find(metric);
    if (found == samples_.end()) {
        return {};
    }
    return {found->second.begin(), found->second.end()};
}

std::size_t MetricsHistory::metric_count() const noexcept {
    return samples_.size();
}

std::size_t MetricsHistory::capacity() const noexcept {
    return capacity_;
}

}  // namespace serverhood::core
