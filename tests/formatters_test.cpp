#include "serverhood/ui/formatters.hpp"

#include <cassert>
#include <chrono>
#include <optional>
#include <limits>

int main() {
    using serverhood::ui::format_bytes;
    using serverhood::ui::format_duration;
    using serverhood::ui::format_percent;
    using serverhood::ui::format_rate;
    using serverhood::ui::make_meter;

    assert(format_bytes(0) == "0 B");
    assert(format_bytes(1024) == "1.0 KiB");
    assert(format_percent(45.25) == "45.2%");
    assert(format_percent(140.0) == "100.0%");
    assert(format_rate(std::nullopt) == "--");
    assert(format_duration(std::chrono::seconds{65}) == "00:01:05");
    assert(make_meter(50.0, 4) == "[##--]");
    assert(format_percent(-12.0) == "0.0%");
    assert(format_percent(std::numeric_limits<double>::quiet_NaN()) == "n/a");
    assert(format_percent(std::numeric_limits<double>::infinity()) == "n/a");
    assert(format_rate(-1.0) == "--");
    return 0;
}
