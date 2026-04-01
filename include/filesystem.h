#pragma once

#include <string>

namespace containerpp {

    struct Mount_paths {
      std::string rootfs; // base image (lower layer)
      std::string upper; // writable layer
      std::string work; // overlayfs workdir
      std::string merged; // final merged mount
    };

    // set up an overlay fs mount combining a read-only rootfs with a wriatble layer.
    // creates the necessary directories under /tmp/containerpp/<container_id>/
    Mount_paths setup_overlay(const std::string& container_id, const std::string& rootfs_path);
   
    // mount /proc, /sys, /dev inside the new root
    bool mount_special_filesystems(const std::string& new_root);

    // pivot_root into the new root filesystem
    bool pivot_root_to(const std::string& new_root);

    // clean up overlay mount and temp directories
    bool cleanup_overlay(const Mount_paths& paths);

}
