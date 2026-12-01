#include "common.h"
#include "echo_server.h"

#include <print>

int main(int argc, char** argv) {
  ignore_sigpipe();

  if (argc < 2) {
    std::println(stderr, "usage: {} <ip:port>", argv[0]);
    return -1;
  }

  auto endpoint = parse_ip_addr(argv[1]);
  if (!endpoint.has_value()) {
    return -2;
  }

  EchoServer server(endpoint.value());
  if (!server.Init()) {
    return -3;
  }

  if (!server.Start()) {
    return -4;
  }

  server.Stop();
  return 0;
}