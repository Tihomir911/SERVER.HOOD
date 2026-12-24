cmake_minimum_required(VERSION 3.25)

project(SERVER.HOOD
    VERSION 0.1.0
    DESCRIPTION "Local-first Linux server monitoring dashboard"
    LANGUAGES CXX
)

# Use a strict, portable C++20 configuration.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep third-party project options focused on the libraries we use.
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

# System libraries used by service probes and background monitoring.
find_package(CURL REQUIRED)
find_package(Threads REQUIRED)

# Keep the executable source list explicit. New modules are added here
# when their implementation files are introduced.
add_executable(server-hood
    src/main.cpp
    src/collectors/system_collector.cpp
    src/agents/system_health_agent.cpp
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
)

target_compile_options(server-hood PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

install(TARGETS server-hood RUNTIME DESTINATION bin)
