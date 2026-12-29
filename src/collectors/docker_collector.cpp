#include "serverhood/collectors/docker_collector.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <mutex>
#include <unistd.h>
#include <string>
#include <utility>

namespace serverhood::collectors {
namespace {

std::size_t append_response(
    char* data, std::size_t size, std::size_t count, void* context) {
    const auto bytes = size * count;
    auto* response = static_cast<std::string*>(context);
    constexpr std::size_t maximum_response_size = 64;
    if (response->size() < maximum_response_size) {
        const auto remaining = maximum_response_size - response->size();
        response->append(data, bytes < remaining ? bytes : remaining);
    }
    return bytes;
}

std::size_t append_json_response(
    char* data, std::size_t size, std::size_t count, void* context) {
    const auto bytes = size * count;
    auto* response = static_cast<std::string*>(context);
    constexpr std::size_t maximum_response_size = 2U * 1024U * 1024U;
    if (bytes > maximum_response_size - response->size()) {
        return 0;
    }
    response->append(data, bytes);
    return bytes;
}

bool initialize_curl() {
    static std::once_flag initialized;
    static CURLcode result = CURLE_FAILED_INIT;
    std::call_once(initialized, [] {
        result = curl_global_init(CURL_GLOBAL_DEFAULT);
    });
    return result == CURLE_OK;
}

void configure_socket_request(
    CURL* handle,
    const std::string& socket_path,
    long timeout_ms,
    std::string& response,
    curl_write_callback callback) {
    curl_easy_setopt(handle, CURLOPT_URL, "http://localhost/");
    curl_easy_setopt(handle, CURLOPT_UNIX_SOCKET_PATH, socket_path.c_str());
    curl_easy_setopt(handle, CURLOPT_NOPROXY, "*");
    curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT_MS, timeout_ms);
    curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, timeout_ms);
    curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(handle, CURLOPT_PROTOCOLS_STR, "http");
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, callback);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &response);
}

}

DockerDaemonMetrics DockerCollector::probe(
    const std::string& socket_path,
    std::chrono::milliseconds timeout) const {
    DockerDaemonMetrics metrics;
    if (socket_path.empty()) {
        metrics.error = "Docker socket path cannot be empty";
        return metrics;
    }
    if (timeout.count() <= 0) {
        metrics.error = "Docker probe timeout must be positive";
        return metrics;
    }
    if (::access(socket_path.c_str(), R_OK | W_OK) != 0) {
        metrics.error = "Docker socket is not accessible at '" + socket_path +
            "': " + std::strerror(errno) +
            ". Check that Docker is running and the current user can access "
            "the socket.";
        return metrics;
    }
    if (!initialize_curl()) {
        metrics.error = "Unable to initialize libcurl";
        return metrics;
    }

    CURL* handle = curl_easy_init();
    if (handle == nullptr) {
        metrics.error = "Unable to create Docker probe request";
        return metrics;
    }

    const auto timeout_ms = static_cast<long>(timeout.count());
    configure_socket_request(handle, socket_path, timeout_ms,
                             metrics.response, append_response);
    curl_easy_setopt(handle, CURLOPT_URL, "http://localhost/_ping");

    const auto result = curl_easy_perform(handle);
    long status = 0;
    if (result == CURLE_OK) {
        curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
    } else {
        metrics.error = curl_easy_strerror(result);
    }
    curl_easy_cleanup(handle);

    metrics.reachable = result == CURLE_OK && status >= 200 && status < 300 &&
                        metrics.response == "OK";
    if (result == CURLE_OK && !metrics.reachable) {
        metrics.error = "Docker daemon returned an unexpected ping response";
    }
    return metrics;
}

DockerDaemonMetrics DockerCollector::collect(
    const std::string& socket_path,
    std::chrono::milliseconds timeout) const {
    auto metrics = probe(socket_path, timeout);
    if (!metrics.reachable) {
        return metrics;
    }

    CURL* handle = curl_easy_init();
    if (handle == nullptr) {
        metrics.error = "Unable to create Docker container request";
        return metrics;
    }

    std::string response;
    configure_socket_request(
        handle, socket_path, static_cast<long>(timeout.count()),
        response, append_json_response);
    curl_easy_setopt(
        handle, CURLOPT_URL, "http://localhost/containers/json?all=1");

    const auto result = curl_easy_perform(handle);
    long status = 0;
    if (result == CURLE_OK) {
        curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
    }
    curl_easy_cleanup(handle);

    if (result != CURLE_OK || status < 200 || status >= 300) {
        metrics.error = result == CURLE_OK
            ? "Docker container list request failed with HTTP " +
                  std::to_string(status)
            : curl_easy_strerror(result);
        return metrics;
    }

    try {
        const auto document = nlohmann::json::parse(response);
        if (!document.is_array()) {
            metrics.error = "Docker container list response is not an array";
            return metrics;
        }

        for (const auto& item : document) {
            if (!item.is_object()) {
                continue;
            }

            DockerContainerMetrics container;
            if (item.contains("Id") && item["Id"].is_string()) {
                container.id = item["Id"].get<std::string>();
                if (container.id.size() > 12) {
                    container.id.resize(12);
                }
            }
            if (item.contains("Image") && item["Image"].is_string()) {
                container.image = item["Image"].get<std::string>();
            }
            if (item.contains("State") && item["State"].is_string()) {
                container.state = item["State"].get<std::string>();
            }
            if (item.contains("Status") && item["Status"].is_string()) {
                container.status = item["Status"].get<std::string>();
            }
            if (item.contains("Names") && item["Names"].is_array() &&
                !item["Names"].empty() && item["Names"][0].is_string()) {
                container.name = item["Names"][0].get<std::string>();
                if (!container.name.empty() &&
                    container.name.front() == '/') {
                    container.name.erase(container.name.begin());
                }
            }
            metrics.containers.push_back(std::move(container));
        }
    } catch (const nlohmann::json::exception&) {
        metrics.error = "Unable to parse Docker container list response";
    }

    return metrics;
}

}
