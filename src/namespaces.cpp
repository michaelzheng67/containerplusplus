#include "namespaces.h"

#include <sched.h>
#include <unistd.h>
#include <sys/wait.h>
#include <cstring>
#include <iostream>

namespace containerpp {
  // stack size for the cloned child
  static constexpr size_t STACK_SIZE = 1024 * 1024; // 1MB

  pid_t clone_with_namespaces(std::function<int()> child_fn) {
    // allocate stack for the child (clone requires us to provide one)
    auto* stack = new (std::nothrow) char[STACK_SIZE];
    if (!stack) {
      std::cerr << "[ns] failed to allocate stack\n";
      return -1;
    }

    // clone() stack grows downward, so pass the top of the allocation
    char* stack_top = stack + STACK_SIZE;

    // we store the function in a static-lifetime wrapper so clone's C callback
    // can invoke it. this is safe because we only run one container at a time
    // in this poc
    static std::function<int()> fn;
    fn = std::move(child_fn);

    auto trampoline = +[](void*) -> int {
      return fn();
    };

    int flags = CLONE_NEWPID // own pid namespace (child sees itself as pid 1)
              | CLONE_NEWNS  // own mount namespace
              | CLONE_NEWUTS // own hostname
              | CLONE_NEWIPC // own IPC
              | CLONE_NEWNET // own network stack
              | SIGCHILD;    // send sigchild to parent on exit
    pid_t pid = clone(trampoline, stack_top, flags, nullptr);
    if (pid == -1) {
      std::cerr << "[ns] clone failed: " << strerror(errno) << "\n";
      delete[] stack;
      return -1;
    }

    // note: we intentionally leak "stack" here -- the child is using it.
    // in production you'd clean it up afetr waitpid()
    return pid;
  }

  int set_container_hostname(const std::string& hostname) {
    if (sethostname(hostname.c_str(), hostname.size()) != 0) {
      std::cerr << "[ns] sethostname failed: " << strerror(errno) << "\n";
      return -1;
    }
    return 0;
  }

}
