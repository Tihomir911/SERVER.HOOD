#include "serverhood/services/service_probe.hpp"

#include <curl/curl.h>

#include <chrono>
#include <cstddef>
#include <string>

namespace serverhood::services {
namespace {

size_t discard_response(char* data, size_t size, size_t count,
                        void* user_data) {
    (void)data;
    (void)user_data;
    return size * count;
}

bool initialize_curl() {
    // Function-local static initialization is thread-safe in C++11 and later.
    static const CURLcode result = curl_global_init(CURL_GLOBAL_DEFAULT);
    return result == CURLE_OK;
}

}  // namespace

ServiceProbeResult HttpServiceProbe::probe(
    const ServiceEndpoint& endpoint) const {
    ServiceProbeResult result;
    result.name = endpoint.name;
    result.url = endpoint.url;

    if (endpoint.url.empty()) {
        result.error = "Service URL is empty";
        return result;
    }

    if (endpoint.timeout.count() <= 0) {
        result.error = "Service timeout must be greater than zero";
        return result;
    }

    if (!initialize_curl()) {
        result.error = "Unable to initialize libcurl";
        return result;
    }

    CURL* handle = curl_easy_init();
    if (handle == nullptr) {
        result.error = "Unable to create HTTP probe handle";
        return result;
    }

    const auto started_at = std::chrono::steady_clock::now();

    curl_easy_setopt(handle, CURLOPT_URL, endpoint.url.c_str());
    curl_easy_setopt(handle, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(handle, CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT_MS,
                     static_cast<long>(endpoint.timeout.count()));
    curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS,
                     static_cast<long>(endpoint.timeout.count()));
    curl_easy_setopt(handle, CURLOPT_HTTPGET, 1L);
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, discard_response);

    const CURLcode request_result = curl_easy_perform(handle);
    if (request_result == CURLE_OK) {
        curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE,
                          &result.http_status);
        result.reachable = result.http_status >= 100 &&
                           result.http_status < 500;
        result.healthy = result.http_status >= 200 &&
                         result.http_status < 400;
    } else {
        result.error = curl_easy_strerror(request_result);
    }

    const auto finished_at = std::chrono::steady_clock::now();
    result.response_time =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            finished_at - started_at);

    curl_easy_cleanup(handle);
    return result;
}

}  // namespace serverhood::services
