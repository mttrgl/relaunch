cmake_minimum_required(VERSION 3.16.0)
project(echo-demo)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wsign-conversion -Werror=sign-conversion)

include_directories(${CMAKE_SOURCE_DIR})

add_executable(tcp_server tcp/tcp_server.cpp utils/fd_guard.cpp)
add_executable(tcp_client tcp/tcp_client.cpp utils/fd_guard.cpp)

add_executable(udp_server udp/udp_server.cpp utils/fd_guard.cpp)
add_executable(udp_client udp/udp_client.cpp utils/fd_guard.cpp)