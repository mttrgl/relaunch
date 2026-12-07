#include "common.h"
#include "echo_client.h"
#include "endpoint.h"

#include <print>

int main(int argc, char** argv) {
    if(argc < 2) {
        std::println(stderr, "usage: {} <ip:port>", argv[0]);
        return -1;
    }
    auto endpoint = parse_ip_addr(argv[1]);
    if(!endpoint.has_value()) {
        return -2;
    }

    if(!ignore_signals()) {
        return -3;
    }

    EchoClient client;
    if(!client.Init(endpoint.value())) {
        return -4;
    }

    std::println("client started: {}", static_cast<std::string>(endpoint.value()));
    client.Start();

    wait_signals();
    client.Stop();

    return 0;
}