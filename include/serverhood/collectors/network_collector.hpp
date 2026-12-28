#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace serverhood::collectors {

struct NetworkInterfaceMetrics {
    std::string name;
    std::uint64_t received_bytes{0};
    std::uint64_t transmitted_bytes{0};
    std::optional<double> receive_bytes_per_second;
    std::optional<double> transmit_bytes_per_second;
    bool virtual_interface{false};
};

struct NetworkAddressMetrics {
    std::string interface;
    std::string address;
    std::string family;
    bool virtual_interface{false};
};

struct NetworkSnapshot {
    std::vector<NetworkInterfaceMetrics> interfaces;
    std::vector<NetworkAddressMetrics> addresses;
    std::vector<std::string> errors;
};

class LinuxNetworkCollector {
public:
    [[nodiscard]] NetworkSnapshot collect(std::string_view interface = {});

private:
    struct PreviousSample {
        std::uint64_t received_bytes{0};
        std::uint64_t transmitted_bytes{0};
        std::chrono::steady_clock::time_point sampled_at;
    };

    std::map<std::string, PreviousSample> previous_samples_;
};

}
