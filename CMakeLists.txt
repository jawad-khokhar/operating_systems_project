cmake_minimum_required(VERSION 3.16)
project(os_http_handler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(http_server
    src/main.cpp
    src/thread_pool.cpp
    src/http_parser.cpp
    src/server.cpp
)

target_include_directories(http_server PRIVATE include)
target_compile_options(http_server PRIVATE -Wall -Wextra -O2)

find_package(Threads REQUIRED)
target_link_libraries(http_server PRIVATE Threads::Threads)
