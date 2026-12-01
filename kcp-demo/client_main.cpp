#include "common.h"
#include "echo_client.h"
#include "endpoint.h"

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

  EchoClient client(endpoint.value());
  if (!client.Init()) {
    return -3;
  }

  return 0;
}