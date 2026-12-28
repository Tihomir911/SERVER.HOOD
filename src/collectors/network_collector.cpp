#include "serverhood/collectors/network_collector.hpp"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/socket.h>

#include <algorithm>
#include <utility>
#include <fstream>
#include <sstream>
#include <set>
#include <string>
#include <cstring>
#include <string_view>

namespace serverhood::collectors {
namespace {

bool is_virtual_interface(std::string_view name) {
    return name.starts_with("docker") || name == "br0" ||
           name.starts_with("br-") || name.starts_with("veth") ||
           name.starts_with("virbr") ||
           name.starts_with("podman") || name.starts_with("cni") ||
           name.starts_with("flannel") || name.starts_with("kube");
}

void collect_local_addresses(NetworkSnapshot& snapshot) {
    struct ifaddrs* interfaces = nullptr;
    if (::getifaddrs(&interfaces) != 0) {
        snapshot.errors.emplace_back("Unable to enumerate local IP addresses");
        return;
    }

    std::set<std::string> seen;
    for (const auto* current = interfaces; current != nullptr;
         current = current->ifa_next) {
        if (current->ifa_addr == nullptr || current->ifa_name == nullptr ||
            (current->ifa_flags & IFF_UP) == 0 ||
            (current->ifa_flags & IFF_LOOPBACK) != 0) {
            continue;
        }

        const int family = current->ifa_addr->sa_family;
        if (family != AF_INET && family != AF_INET6) {
            continue;
        }

        char address[INET6_ADDRSTRLEN]{};
        const void* source = nullptr;
        if (family == AF_INET) {
            source = &reinterpret_cast<const sockaddr_in*>(
                current->ifa_addr)->sin_addr;
        } else {
            source = &reinterpret_cast<const sockaddr_in6*>(
                current->ifa_addr)->sin6_addr;
        }

        if (::inet_ntop(family, source, address, sizeof(address)) == nullptr) {
            continue;
        }

        std::string value{address};
        if (family == AF_INET6 && value.starts_with("fe80:")) {
            value += "%" + std::string{current->ifa_name};
        }

        const std::string key =
            std::string{current->ifa_name} + "|" + value;
        if (!seen.insert(key).second) {
            continue;
        }

        const std::string_view interface_name{current->ifa_name};
        snapshot.addresses.push_back(NetworkAddressMetrics{
            current->ifa_name, value, family == AF_INET ? "IPv4" : "IPv6",
            is_virtual_interface(interface_name)});
    }

    ::freeifaddrs(interfaces);
    std::sort(snapshot.addresses.begin(), snapshot.addresses.end(),
              [](const NetworkAddressMetrics& left,
                 const NetworkAddressMetrics& right) {
                  if (left.virtual_interface != right.virtual_interface) {
                      return !left.virtual_interface;
                  }
                  if (left.family != right.family) {
                      return left.family == "IPv4";
                  }
                  if (left.interface != right.interface) {
                      return left.interface < right.interface;
                  }
                  return left.address < right.address;
              });
}

}

NetworkSnapshot LinuxNetworkCollector::collect(std::string_view interface) {
    NetworkSnapshot snapshot;
    std::ifstream input{"/proc/net/dev"};
    if (!input) {
        snapshot.errors.emplace_back("Unable to read /proc/net/dev");
        collect_local_addresses(snapshot);
        return snapshot;
    }

    std::string line;
    std::getline(input, line);
    std::getline(input, line);

    const auto now = std::chrono::steady_clock::now();
    while (std::getline(input, line)) {
        const auto separator = line.find(':');
        if (separator == std::string::npos) {
            continue;
        }

        auto name = line.substr(0, separator);
        const auto first = name.find_first_not_of(" \t");
        const auto last = name.find_last_not_of(" \t");
        if (first == std::string::npos) {
            continue;
        }
        name = name.substr(first, last - first + 1);

        if (!interface.empty() && name != interface) {
            continue;
        }

        std::istringstream counters{line.substr(separator + 1)};
        std::uint64_t received = 0;
        std::uint64_t ignored = 0;
        std::uint64_t transmitted = 0;
        if (!(counters >> received >> ignored >> ignored >> ignored
                       >> ignored >> ignored >> ignored >> ignored
                       >> transmitted)) {
            snapshot.errors.emplace_back(
                "Unable to parse counters for interface: " + name);
            continue;
        }

        NetworkInterfaceMetrics metrics;
        metrics.name = name;
        metrics.virtual_interface = is_virtual_interface(name);
        metrics.received_bytes = received;
        metrics.transmitted_bytes = transmitted;

        const auto previous = previous_samples_.find(name);
        if (previous != previous_samples_.end() &&
            received >= previous->second.received_bytes &&
            transmitted >= previous->second.transmitted_bytes) {
            const auto elapsed = std::chrono::duration<double>(
                now - previous->second.sampled_at).count();
            if (elapsed > 0.0) {
                metrics.receive_bytes_per_second =
                    static_cast<double>(received - previous->second.received_bytes) /
                    elapsed;
                metrics.transmit_bytes_per_second =
                    static_cast<double>(transmitted - previous->second.transmitted_bytes) /
                    elapsed;
            }
        }

        previous_samples_[name] = PreviousSample{received, transmitted, now};
        snapshot.interfaces.push_back(std::move(metrics));
    }

    if (!interface.empty() && snapshot.interfaces.empty()) {
        snapshot.errors.emplace_back(
            "Network interface was not found: " + std::string{interface});
    }

    collect_local_addresses(snapshot);
    std::sort(snapshot.interfaces.begin(), snapshot.interfaces.end(),
              [](const NetworkInterfaceMetrics& left,
                 const NetworkInterfaceMetrics& right) {
                  if (left.virtual_interface != right.virtual_interface) {
                      return !left.virtual_interface;
                  }
                  return left.name < right.name;
              });
    return snapshot;
}

}
