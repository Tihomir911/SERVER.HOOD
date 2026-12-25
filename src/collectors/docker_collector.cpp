#include "serverhood/collectors/docker_collector.hpp"

#include <curl/curl.h>

#include <mutex>
#include <string>

namespace serverhood::collectors {
namespace {

std::size_t append_response(char* data, std::size_t size,
                            std::size_t count, void* context) {
    const auto bytes = size * count;
    auto* response = static_cast<std::string*>(context);
    constexpr std::size_t maximum_response_size = 64;
    if (response->size() < maximum_response_size) {
        const auto remaining = maximum_response_size - response->size();
        response->append(data, bytes < remaining ? bytes : remaining);
    }
    return bytes;
}

bool initialize_curl() {
    static std::once_flag initialized;
    static CURLcode result = CURLE_FAILED_INIT;
    std::call_once(initialized, [] { result = curl_global_init(CURL_GLOBAL_DEFAULT); });
    return result == CURLE_OK;
}

}  // namespace

DockerDaemonMetrics DockerCollector::probe(
    const std::string& socket_path, std::chrono::milliseconds timeout) const {
    DockerDaemonMetrics metrics;
    if (socket_path.empty()) {
        metrics.error = "Docker socket path cannot be empty";
        return metrics;
    }
    if (timeout.count() <= 0) {
        metrics.error = "Docker probe timeout must be positive";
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
    curl_easy_setopt(handle, CURLOPT_URL, "http://localhost/_ping");
    curl_easy_setopt(handle, CURLOPT_UNIX_SOCKET_PATH, socket_path.c_str());
    curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT_MS, timeout_ms);
    curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, timeout_ms);
    curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(handle, CURLOPT_PROTOCOLS_STR, "http");
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, append_response);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &metrics.response);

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

}  // namespace serverhood::collectors
