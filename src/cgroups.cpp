#include "cgroups.h"
#include <sys/stat.h>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

namespace containerpp {

  static constexpr const char* CGROUP_ROOT = "/sys/fs/cgroup/containerpp";

  Cgroup_manager::Cgroup_manager(const std::string& container_id): _path(std::string(CGROUP_ROOT) + "/" + container_id) {}

  Cgroup_manager::~Cgroup_manager() = default;
  
  bool Cgroup_manager::create() {
    std::error_code ec;
    fs::create_directories(_path, ec);
    if (ec) {
      std::cerr << "[cgroup] mkdir " << _path << " failed: " << ec.message() << "\n";
      return false;
    }

    std::cout << "[cgroup] created " << _path << "\n";
    return true;
  }

  bool Cgroup_manager::apply(const Resource_limits& limits) {
    if (limits.memory_bytes) {
      if (!write_file("memory.max", std::to_string(*limits.memory_bytes))) return false;
      std::cout << "[cgroup] memory.max = " << *limits.memory_bytes << "\n";
    }

    if (limits.max_pids) {
      if (!write_file("pids.max", std::to_string(*limits.max_pids))) return false;
      std::cout << "[cgroup] pids.max = " << *limits.max_pids << "\n";
    }

    if (limits.cpu_percent) {
      // cpu.max format: "$QUOTA $PERIOD" - e.g "50000 100000" = 50%
      int period = 100000;
      int quota = (*limits.cpu_percent * period) / 100;
      std::sstring val = std::to_string(quota) + " " + std::to_string(period);
      if (!write_file("cpu.max", val)) return false;
      std::cout << "[cgroup] cpu.max = " << val << "\n";
    }
    return true;
  }

  bool Cgroup_manager::assign(pid_t pid) {
    if (!write_file("cgroup.procs", std::to_string(pid)) return false;
    std::cout << "[cgroup] assigned PID " << pid << "\n";
    return true;
  }

  bool Cgroup_manager::destroy() {
    std::error_code ec;
    fs::remove(_path, ec); // rmdir -- only works if empty (no processes)
    if (ec) {
      std::cerr << "[cgroup] cleanup " << _path << " failed: " << ec.message() << "\n";
      return false;
    }
    return true;
  }

  bool Cgroup_manager::write_file(const std::string& filename, const std::string& value) {
    std::string filepath = _path + "/" + filename;
    std::ofstream ofs(filepath);
    if (!ofs) {
      std::cerr << "[cgroup] failed to open " << filepath << ": " << strerror(errno) << "\n";
      return false;
    }
    ofs << value;
    ofs.close();
    return true;
  }

}





