cmake_minimum_required(VERSION 3.16.0)
cmake_policy(SET CMP0169 OLD)
project(kcp-demo)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(kcp
    GIT_REPOSITORY https://github.com/skywind3000/kcp.git
    GIT_TAG master
    GIT_SHALLOW ON
)
FetchContent_GetProperties(kcp)
if(NOT kcp_POPULATED)
    FetchContent_Populate(kcp)
endif()

add_library(kcp STATIC
    ${kcp_SOURCE_DIR}/ikcp.c
)
target_include_directories(kcp PUBLIC ${kcp_SOURCE_DIR})
set_target_properties(kcp PROPERTIES C_STANDARD 11)

# ============ echo_server ============
add_executable(echo_server
    server_main.cpp
    echo_server.cpp
    session.cpp
    socket.cpp
)
target_link_libraries(echo_server PRIVATE kcp)

# ============ echo_client ============
add_executable(echo_client
    client_main.cpp
    echo_client.cpp
    session.cpp
    socket.cpp
)
target_link_libraries(echo_client PRIVATE kcp)