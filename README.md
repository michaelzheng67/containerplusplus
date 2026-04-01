containerpp - a minimal container runtime in c++
a proof-of-concept container runtime that demonstrates the core linux primitives behind docker: namespaces, cgroups, overlayfs, and pivot_root.

what it does

when you run sudo ./containerpp run ./rootfs /bin/sh, it:
1. clones a child process with new PID, mount, UTS, IPC, and network namespaces
2. Mounts an overlayfs combining your rootfs (read-only) with a writable upper layer
3. mounts /proc, /sys, /dev inside the container
4. pivot_root swaps the filesystem root so the container only sees its own rootfs
5. creates a cgroup and applies memory/PID/CPU limits
6. execs the requested command (the child becomes PID 1 in its namespace)

requirements 
linux (kernel 4.x+, cgroup v2)
cmake 3.20+
gcc 13+ or clang 17+ (c++23)
root privileges (sudo)

build

mkdir build && cd build
cmake ..
make

setup a root filesystem

download and extract alpine's mini rootfs:
# from the project root
mkdir rootfs && cd rootfs
curl -O https://dl-cdn.alpinelinux.org/alpine/v3.19/releases/x86_64/alpine-minirootfs-3.19.1-x86_64.tar.gz
tar xzf alpine-minirootfs-3.19.1-x86_64.tar.gz
rm alpine-minirootfs-3.19.1-x86_64.tar.gz
cd ..

run

# basic - drops you into a shell inside the container
sudo ./build/containerpp run ./rootfs /bin/sh

# with resource limits
sudo ./build/containerpp run \
--hostname mybox \
--memory 67108864 \
--pids 64 \
--cpu 50 \
./rootfs /bin/sh

once inside the container, try:
hostname    # -> "mybox"
ps aux      # -> only PID 1 (your shell)
ls /        # alpine's filesystem, not the host
cat /etc/os-release
echo "hello" > /tmp/test.txt # writes to the overlay upper layer

how it maps to docker

containerpp
clone(CLONE_NEWPID...) -> runc create
overlayfs mount -> overlay2 storage driver
pivot_root() -> container root isolation
cgroup v2 writes -> --memory, --cpus flags
execvp() -> container entrypoint/cmd

things it doesn't have:
- networking (veth pairs, bridge, NAT)
- image pulling / OCI format
- daemon / client architecture
- user namespace mapping
- seccomp / capability dropping
- volume mounts
- logging

