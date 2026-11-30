#include "echo_server.h"

#include <cstdlib>

int main(int argc, char **argv) {
  IgnoreSigpipe();

  uint16_t port = 9000;
  if (argc > 1) {
    port = static_cast<uint16_t>(std::atoi(argv[1]));
  }

  EchoServer server(port);
  server.Run();
  return 0;
}