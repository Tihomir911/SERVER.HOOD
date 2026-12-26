#pragma once

#include <chrono>
#include <cstddef>
#include <cstddef>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace serverhood::core {

struct MetricSample {
    std::chrono::system_clock::time_point recorded_at;
    double value{0.0};
};

class MetricsHistory {
public:
    explicit MetricsHistory(std::size_t capacity = 60);

    void set_capacity(std::size_t capacity);
    void append(const std::string& metric, MetricSample sample);

    [[nodiscard]] std::vector<MetricSample> samples(
        const std::string& metric) const;
    [[nodiscard]] std::size_t metric_count() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;

private:
    std::size_t capacity_;
    std::map<std::string, std::deque<MetricSample>> samples_;
};

}  // namespace serverhood::core
