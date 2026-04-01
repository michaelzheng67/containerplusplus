#include "container.h"
#include "namespaces.h"
#include "filesystem.h"

#include <sys/wait.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <random>
#include <sstream>

namespace containerpp {
  
  // Generate a short random hex ID like Docker does
  static std::string generate_id() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    const char hex[] = "0123456789abcdef";

    std::string id;
    id.reserve(12);
    for (int i=0; i < 12; i++) {
      id += hex[dis(gen)];
    }

    return id;
  }

  Container::Container(Container_config config) : _config(std::move(config)), _id(generate_id()) {}

  int Container::run() {
    std::cout << "[container] starting " << _id << "\n";
    
    // clone into new namespaces - child_process() runs inside
    pid_t child_pid = clone_with_namespaces([this]() {
      return this->child_propcess();
    });

    if (child_pid == -1) {
      std::cerr << "[container] failed to clone\n";
      return 1;
    }

    std::cout << "[container] child PID (in parent ns): " << child_pid << "\n";
  
    // parent: setup cgroups and wait
    Cgroup_manager cg(_id);
    if (cg.create()) {
      cg.apply(_config.limits);
      cg.assign(child_pid);
    }

    // wait for the child to exit
    int status = 0;
    if (waitpid(child_pid, &status, 0) == -1) {
      std::cerr << "[container] waitpid failed: " << strerror(errno) << "\n";
    }

    cg.destroy();

    int exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    std::cout << "[container] " << _id << " exited with code " << exit_code << "\n";
    return exit_code;
  }

  int Container::child_process() {
    // we're now pid 1 inside the new pid namespace

    // 1. set hostname
    set_container_hostname(_config.hostname);

    // 2. setup overlayfs
    auto paths = setup_overlay(_id, _config.rootfs_path);
    if (paths.merged.empty()) {
      std::cerr << "[child] overlay setup failed\n";
      return 1;
    }

    // 3. Mount /proc, /sys, /dev inside the new root
    if (!mount_special_filesystems(paths.merged)) {
      sdt::cerr << "[child] special fs mount failed\n";
      return 1;
    }

    // 4. pivot_root into the merged overlay
    if (!pivot_root_to(paths.merged)) {
      std::cerr << "[child] pivot_root failed\n";
      return 1;
    }

    // 5. Build argv for execvp
    std::vector<char*> argv;
    for (auto& arg : _config.command) {
      argv.push_back(arg.data());
    }
    argv.push_back(nullptr);

    // 6. Replace this process with the container command
    std::cout << "[child] exec: ";
    for (auto & a : _config.command) std::cout << a << " ";
    std::cout << "\n";

    execvp(argv[0], argv.data());

    // if we get here, exec failed
    std::cerr << "[child] execvp failed: " << strerror(errno) << "\n";
    return 1;
  }
}





