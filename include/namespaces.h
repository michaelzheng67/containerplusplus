#pragma once

#include <sys/types.h>
#include <functional>
#include <string>

namespace containerpp {

  // clone a child process with new PID, mount, UTC, IPC, and network namespaces.
  // returns the child PID on success, -1 on failure
  pid_t clone_with_namespaces(std::functional<int()> child_fn);

  // set the hostname inside the new UTS namespace
  int set_container_hostname(const std::string& hostname);
}
