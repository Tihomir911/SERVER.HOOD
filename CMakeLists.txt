cmake_minimum_required(VERSION 3.25)

project(SERVER.HOOD
    VERSION 0.1.0
    DESCRIPTION "Local-first Linux server monitoring dashboard"
    LANGUAGES CXX
)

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

add_executable(server-hood
    src/main.cpp
)

target_include_directories(server-hood PRIVATE include)

target_link_libraries(server-hood
    PRIVATE
        ftxui::ftxui
)

target_compile_options(server-hood PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

install(TARGETS server-hood RUNTIME DESTINATION bin)
