#include "common.h"
#include "echo_server.h"

#include <print>

int main(int argc, char** argv) {
    if(argc < 2) {
        std::println(stderr, "usage: {} <ip:port>", argv[0]);
        return -1;
    }
    auto endpoint = parse_ip_addr(argv[1]);
    if(!endpoint.has_value()) {
        std::println(stderr, "parse_ip_addr failed: {}", argv[1]);
        return -2;
    }

    if(!ignore_signals()) {
        std::println(stderr, "ignore_signals failed");
        return -3;
    }

    EchoServer server(endpoint.value());
    if(!server.Init()) {
        std::println(stderr, "server.Init failed");
        return -4;
    }

    server.Start();

    wait_signals();
    server.Stop();

    std::println("server stopped");
    return 0;
}