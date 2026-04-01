#pragma once

#include "cgroups.h"
#include <string>
#include <vector>

namespace containerpp {

  struct Container_config {
    std::string rootfs_path;
    std::string hostname = "container";
    std::vector<std::string> command;
    resource_limits limits;
  };

  class Container {
    int child_process();
    Container_config _config;
    std::string _id;

  public:
    explicit Container(Container_config config);

    // run the container: clone -> setup fs -> apply cgroups -> exec command
    // returns the child's exit status
    int run();

  };

}
