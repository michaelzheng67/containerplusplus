#include "container.h"

#include <iostream>
#include <string>
#include <vector>
#include <unistd.h>

static void print_usage(const char* prog) {
  std::cout << "Usage: " << prog << " run [OPTIONS] <rootfs-path> <command> [args...]\n"
    << "\n"
    << "A minimal container runtime.\n"
    << "\n"
    << "Options:\n"
    << "  --hostname <name> Set container hostname (default: container)\n"
    << "  --memory <bytes>  Memory limit in bytes\n"
    << "  --pids <n>        Max number of processes\n"
    << "  --cpu <percent>   CPU limit as percentage (1-100)\n"
    << "\n"
    << "Example:\n"
    << "  sudo " << prog << " run --hostname alpine --memory 67108864 ./rootfs /bin/sh\n";
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    print_usage(argv[0]);
    return 1;
  }

  std::string subcmd = argv[1];
  if (subcmd != "run") {
    std::cerr << "Unknown command: " << subcmd << "\n";
    print_usage(argv[0]);
    return 1;
  }

  if (getuid() != 0) {
    std::cerr << "Error must run as root (namespaces and mounts require CAP_SYS_ADMIN)\n";
    return 1;
  }

  // parse options
  conainerpp::Container_config config;
  config.hostname = "container";

  int i = 2;
  while (i < argc && std::string(argv[i]).starts_with("--")) {
  }
}





