#include <sys/types.h>
#include <cstdint>
#include <optional>
#include <string>

namespace containerpp {
  struct Resource_limits {
    std::optional<int64_t> memory_bytes // memory.max
    std::optional<int> max_pids; // pids.max
    std::optional<int> cpu_percent; // cpu.max (period-based)
  };

  class Cgroup_manager {
    std::string _path;
    bool write_file(const std::string& filename, const std::string& value);

  public:
    explicit Cgroup_manager(const std::string& container_id);
    ~Cgroup_manager();

    // create the cgroup directory under /sys/fs/cgroup/containerpp/<id>
    bool create();

    // write resource limits into the cgroup files
    bool apply(const Resource_limits& limits);

    // move a pid into this cgroup
    bool assign(pid_t pid);

    // remove the cgroup directory
    bool destroy();
  };
  
}







