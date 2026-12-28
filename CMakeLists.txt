cmake_minimum_required(VERSION 3.25)

project(SERVER.HOOD
    VERSION 0.1.0
    DESCRIPTION "Local-first Linux server monitoring dashboard"
    LANGUAGES CXX
)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
    GIT_TAG v7.0.3
)

FetchContent_MakeAvailable(ftxui)

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(CURL REQUIRED)
find_package(Threads REQUIRED)

add_executable(server-hood
    src/main.cpp
    src/core/config_loader.cpp
    src/ai/ollama_provider.cpp
    src/core/dashboard_controller.cpp
    src/ui/formatters.cpp
    src/ui/panels.cpp
    src/ui/dashboard.cpp
    src/ui/sparkline.cpp
    src/ui/clipboard.cpp
    src/collectors/host_collector.cpp
    src/core/event_log.cpp
    src/agents/watchdog_advisor.cpp
    src/agents/network_health_agent.cpp
    src/collectors/system_collector.cpp
    src/core/monitoring_config.cpp
    src/core/monitoring_snapshot.cpp
    src/core/monitoring_engine.cpp
    src/core/metrics_history.cpp
    src/agents/storage_health_agent.cpp
    src/agents/docker_health_agent.cpp
    src/collectors/storage_collector.cpp
    src/collectors/network_collector.cpp
    src/collectors/docker_collector.cpp
    src/agents/system_health_agent.cpp
    src/agents/service_health_agent.cpp
    src/agents/agent_coordinator.cpp
    src/services/service_probe.cpp
)

target_include_directories(server-hood
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(server-hood
    PRIVATE
        ftxui::ftxui
        CURL::libcurl
        Threads::Threads
        nlohmann_json::nlohmann_json
)

target_compile_options(server-hood PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

install(TARGETS server-hood RUNTIME DESTINATION bin)

if(BUILD_TESTING)
    add_executable(config-loader-test
        tests/config_loader_test.cpp
        src/core/config_loader.cpp
        src/core/monitoring_config.cpp
    )
    target_include_directories(config-loader-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(config-loader-test PRIVATE nlohmann_json::nlohmann_json)
    target_compile_options(config-loader-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME config-loader COMMAND config-loader-test)

    add_executable(formatters-test
        tests/formatters_test.cpp
        src/ui/formatters.cpp
    )
    target_include_directories(formatters-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_options(formatters-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME formatters COMMAND formatters-test)

    add_executable(host-collector-test
        tests/host_collector_test.cpp
        src/collectors/host_collector.cpp
    )
    target_include_directories(host-collector-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_options(host-collector-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME host-collector COMMAND host-collector-test)

    add_executable(ollama-provider-test
        tests/ollama_provider_test.cpp
        src/ai/ollama_provider.cpp
    )
    target_include_directories(ollama-provider-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(ollama-provider-test PRIVATE
        CURL::libcurl
        nlohmann_json::nlohmann_json
    )
    target_compile_options(ollama-provider-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME ollama-provider COMMAND ollama-provider-test)

    add_executable(event-log-test
        tests/event_log_test.cpp
        src/core/event_log.cpp
    )
    target_include_directories(event-log-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(event-log-test PRIVATE nlohmann_json::nlohmann_json)
    target_compile_options(event-log-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME event-log COMMAND event-log-test)

    add_executable(ui-helpers-test
        tests/ui_helpers_test.cpp
        src/ui/clipboard.cpp
    )
    target_include_directories(ui-helpers-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_options(ui-helpers-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME ui-helpers COMMAND ui-helpers-test)

    add_executable(sparkline-test
        tests/sparkline_test.cpp
        src/ui/sparkline.cpp
    )
    target_include_directories(sparkline-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_options(sparkline-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME sparkline COMMAND sparkline-test)

    add_executable(network-health-agent-test
        tests/network_health_agent_test.cpp
        src/agents/network_health_agent.cpp
    )
    target_include_directories(network-health-agent-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_options(network-health-agent-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME network-health-agent COMMAND network-health-agent-test)

    add_executable(system-health-agent-test
        tests/system_health_agent_test.cpp
        src/agents/system_health_agent.cpp
    )

    target_include_directories(system-health-agent-test
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_compile_options(system-health-agent-test PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
    )

    add_test(
        NAME system-health-agent
        COMMAND system-health-agent-test
    )

    add_executable(agent-coordinator-test
        tests/agent_coordinator_test.cpp
        src/agents/agent_coordinator.cpp
    )

    target_include_directories(agent-coordinator-test
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_compile_options(agent-coordinator-test PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
    )

    add_test(
        NAME agent-coordinator
        COMMAND agent-coordinator-test
    )

    add_executable(service-health-agent-test
        tests/service_health_agent_test.cpp
        src/agents/service_health_agent.cpp
    )

    target_include_directories(service-health-agent-test
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_compile_options(service-health-agent-test PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
    )

    add_test(
        NAME service-health-agent
        COMMAND service-health-agent-test
    )

    add_executable(service-probe-test
        tests/service_probe_test.cpp
        src/services/service_probe.cpp
    )

    target_include_directories(service-probe-test
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(service-probe-test
        PRIVATE
            CURL::libcurl
    )

    target_compile_options(service-probe-test PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
    )

    add_test(
        NAME service-probe
        COMMAND service-probe-test
    )

    add_executable(storage-collector-test
        tests/storage_collector_test.cpp
        src/collectors/storage_collector.cpp
    )
    target_include_directories(storage-collector-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_options(storage-collector-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME storage-collector COMMAND storage-collector-test)

    add_executable(network-collector-test
        tests/network_collector_test.cpp
        src/collectors/network_collector.cpp
    )
    target_include_directories(network-collector-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_options(network-collector-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME network-collector COMMAND network-collector-test)

    add_executable(docker-collector-test
        tests/docker_collector_test.cpp
        src/collectors/docker_collector.cpp
    )
    target_include_directories(docker-collector-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(docker-collector-test PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)
    target_compile_options(docker-collector-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    add_test(NAME docker-collector COMMAND docker-collector-test)

    add_executable(metrics-history-test tests/metrics_history_test.cpp
        src/core/metrics_history.cpp)
    target_include_directories(metrics-history-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_compile_options(metrics-history-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    add_test(NAME metrics-history COMMAND metrics-history-test)

    add_executable(storage-health-agent-test
        tests/storage_health_agent_test.cpp
        src/agents/storage_health_agent.cpp)
    target_include_directories(storage-health-agent-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_compile_options(storage-health-agent-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    add_test(NAME storage-health-agent COMMAND storage-health-agent-test)

    add_executable(docker-health-agent-test
        tests/docker_health_agent_test.cpp
        src/agents/docker_health_agent.cpp)
    target_include_directories(docker-health-agent-test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_compile_options(docker-health-agent-test PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    add_test(NAME docker-health-agent COMMAND docker-health-agent-test)
endif()
