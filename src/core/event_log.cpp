#include "serverhood/core/event_log.hpp"

#include <algorithm>
#include <utility>

namespace serverhood::core {

EventLog::EventLog(std::size_t capacity)
    : capacity_(capacity) {}

void EventLog::set_capacity(std::size_t capacity) {
    capacity_ = std::max<std::size_t>(1, capacity);
    if (entries_.size() > capacity_) {
        entries_.erase(entries_.begin(),
                       entries_.begin() +
                           static_cast<std::ptrdiff_t>(entries_.size() - capacity_));
    }
}

void EventLog::append(EventRecord event) {
    if (capacity_ == 0) {
        return;
    }
    if (!entries_.empty()) {
        const auto& last = entries_.back();
        if (last.severity == event.severity &&
            last.source == event.source &&
            last.message == event.message) {
            return;
        }
    }

    entries_.push_back(std::move(event));
    if (entries_.size() > capacity_) {
        entries_.erase(entries_.begin());
    }
}

const std::vector<EventRecord>& EventLog::entries() const noexcept {
    return entries_;
}

std::size_t EventLog::capacity() const noexcept {
    return capacity_;
}

}
