#include "echo_server.h"

#include <charconv>
#include <cstdlib>
#include <print>

int main(int argc, char **argv) {
  IgnoreSigpipe();

  uint16_t port = 9000;
  if (argc > 1) {
    int portVal = 0;
    auto [ptr, ec] = std::from_chars(argv[1], argv[1] + std::strlen(argv[1]), portVal);
    if (ec != std::errc{} || portVal <= 0 || portVal > 65535) {
      std::println(stderr, "bad port: {}", argv[1]);
      return 1;
    }
    port = static_cast<uint16_t>(portVal);
  }

  EchoServer server(port);
  server.Run();
  return 0;
}