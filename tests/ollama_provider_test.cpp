#include "serverhood/ai/ai_provider.hpp"

#include <cassert>
#include <string>

int main() {
    using serverhood::ai::is_loopback_endpoint;

    assert(is_loopback_endpoint("http://127.0.0.1"));
    assert(is_loopback_endpoint("http://127.0.0.1:11434"));
    assert(is_loopback_endpoint("http://localhost:11434/"));
    assert(is_loopback_endpoint("http://[::1]:11434"));

    assert(!is_loopback_endpoint("https://127.0.0.1:11434"));
    assert(!is_loopback_endpoint("http://192.0.2.10:11434"));
    assert(!is_loopback_endpoint("http://localhost.example:11434"));
    assert(!is_loopback_endpoint("http://localhost.:11434"));
    assert(!is_loopback_endpoint("http://127.0.0.2:11434"));
    assert(!is_loopback_endpoint("http://[::1]:0"));
    assert(!is_loopback_endpoint("http://localhost@192.0.2.10"));
    assert(!is_loopback_endpoint("http://localhost:70000"));
    assert(!is_loopback_endpoint("http://localhost:11434/api"));
    assert(!is_loopback_endpoint("http://127.0.0.1:11434?target=remote"));

    return 0;
}
