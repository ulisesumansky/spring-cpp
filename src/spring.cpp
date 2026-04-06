#include <gst/gst.h>
#include <iostream>
#include <string>

#include "server.hpp"

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: spring <config.json>" << std::endl;
    return -1;
  }

  gst_init(&argc, &argv);

  std::string config_path = argv[1];
  Server server;
  server.run(config_path);

  return 0;
}
