cmake_minimum_required(VERSION 3.16.0)
project(echo-demo)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(tcp_server tcp_server.cpp fd_guard.cpp)
add_executable(tcp_client tcp_client.cpp fd_guard.cpp)