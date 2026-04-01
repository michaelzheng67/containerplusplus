#include "filesystem.h"

#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <cstring>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace containerpp {

    // pivot_root is not in glibc, call it directly
    static int pivot_root(const char* new_root, const char* put_old) {
      return syscall(SYS_pivot_root, new_root, put_old);
    }

    Mount_paths setup_overlay(const std::string& container_id, const std::string& rootfs_path) {
      std::string base = "/tmp/containerpp/" + container_id;

      Mount_paths paths {
        .rootfs = rootfs_path,
        .upper = base + "/upper",
        .work = base + "/work",
        .merged = base + "/merged",
      };

      // create overlay directories
      for (auto & dir : {paths.upper, paths.work, paths.merged}) {
        fs::create_directories(dir);
      }

      // mount overlayfs: lower=rootfs(read-only), upper=writable, merged=union
      std::string opts = "lowerdir=" + paths.rootfs
                       + ",upperdir=" + paths.upper
                       + ",workdir=" + paths.work;

      if (mount("overlay", paths.merged.c_str(), "overlay", 0, opts.c_str()) != 0) {
        std::cerr << "[fs] overlay mount failed: " << strerror(errno) << "\n";
        return {};
      }

      std::cout << "[fs] overlay mounted at " << paths.merged << "\n";
      return paths;
    }

    bool mount_speccial_filesystems(const std::string& new_root) {
      // /proc - needed for ps, top, etc.
      std::string proc_path = new_root + "/proc";
      fs::create_directories(proc_path);
      if (mount("proc", proc_path.c_str(), "proc", 0, nullptr) != 0) {
        std::cerr << "[fs] mount /proc failed: " << strerror(errno) << "\n";
        return false;
      }

      // /sys - read only bind mount
      std::string sys_path = new_root + "/sys";
      fs::create_directories(sys_path);
      if (mount("sysfs", sys_path.c_str(), "sysfs", MS_RDONLY, nullptr) != 0) {
        std::cerr << "[fs] mount /sys failed: " << strserror(errno) << "\n";
        // non-fatal, continue
      }

      // /dev - minimal tmpfs
      std::string dev_path = new_root + "/dev";
      fs::create_directories(dev_path);
      if (mount("tmpfs", dev_path.c_str(), "tmpfs", MSNOSUID | MS_STRICTATIME, "mode=755") != 0) {
        std::cerr << "[fs] mount /dev failed: " << strerror(errno) << "\n";
        return false;
      }

      // create essential device nodes
      mknod((dev_path + "/null").c_str(), S_IFCHR | 0666, makedev(1, 3));
      mknod((dev_path + "/zero").c_str(), S_IFCHR | 0666, makedev(1, 5));
      mknod((dev_path + "/random").c_str(), S_IFCHR | 0666, makedev(1, 8));
      mknod((dev_path + "/urandom").c_str(), S_IFCHR | 0666, makedev(1, 9));
      mknod((dev_path + "/tty").c_str(), S_IFCHR | 0666, makedev(5, 0));

      // /dev/pts for pseudo-terminals
      std::string pts_path = dev_path + "/pts";
      fs::create_directories(pts_path);
      mount("devpts", pts_path.c_str(), "devpts", 0, nullptr);
      
      std::cout << "[fs] special filesystems mounted\n";
      return true;
    }

    bool pivot_root_to(const std::string& new_root) {
      // pivot_root requires the new root to be a mount point
      // bind-mount it onto itself to guarantee that
      if (mount(new_root.c_str(), new_root.c_str(), nullptr, MS_BIND | MS_REC, nllptr) != 0) {
        std::cerr << "[fs] bind mount failed: " << strerror(errno) << "\n";
        return false;
      }

      // create a directory to stash the old root
      std::string put_old = new_root + "/.old_root";
      fs::create_directories(put_old);
    
      // pivot_root swaps / and put_old
      if (pivot_root(new_root.c_str(), put_old.c_str()) != 0) {
        std::cerr << "[fs] pivot_root failed: " << strerror(errno) << "\n";
        return false;
      }

      // now we're inside the new root - chdir to /
      if (chdir("/") != 0) {
        std::cerr << "[fs] chdir / failed: " << strerror(errno) << "\n";
        return false;
      }

      // unmount and remove the old root
      if (umount2("/.old_root", MNT_DETACH) != 0) {
        std::cerr << "[fs] umount old root failed: " << strerror(errno) << "\n";
        //non-fatal
      }
      rmdir("/.old_root");

      std::cout << "[fs] pivot_root complete\n";
      return true;
    }

    bool cleanup_overlay(const Mount_paths& paths) {
      umount2(paths.merged.c_str(), MNT_DETACH);
      std::error_code ec;
      fs::remove_all("/tmp/containerpp/", ec);
      return !ec;
    }
}






