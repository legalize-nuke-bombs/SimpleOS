# About

A simple amd64 operating system created for educational purposes.

![](docs/1.png)

![](docs/2.png)

# Build
Requires CMake 4.0, Ninja and LLVM. Debug and Release use `cmake-build-debug` and `cmake-build-release` respectively.

```sh
cmake --preset debug
ninja -C cmake-build-debug
ninja -C cmake-build-debug deploy
```

The deploy target builds the required targets and recreates `deploy/EFI/BOOT`. Application data is copied directly from each `data/` directory on every deploy, including files added after CMake configuration.

# Loader
## Features
* Simple initramfs builder
* Recovery console (simple file operations, text editor, etc.)
# Kernel
## Features
* Keyboard support (PC/2)
* Allocator
* Disk module (VFS)
* Protected virtual terminals
* Multitasking
* Secure random module (memory noise, jitter, rdrand, rdseed, fast key erasure, periodic reseed, etc.)
* Integrity module (software signatures checker)
* Config support
* Clock module (UEFI RTC, timer-driven)
# Userspace
## Libс
### Libc
Ported with picolibc. Located [here](userspace/libs/picolibc).
### SDL3
Located [here](userspace/libs/SDL3).
## Applications
### Initd
A simple daemon that reads A:/initd.conf and launches one executable per line with the specified arguments. Located [here](userspace/applications/initd).
### Window manager
Launches the graphical user interface in the specified virtual terminal. Located [here](userspace/applications/window_manager).
### Vterminal
Launches a simple terminal capable of running applications in the specified virtual terminal. Located [here](userspace/applications/vterminal).
### Hello world
Simple stdout / stderr test application. Located [here](userspace/applications/hello_world).
### Sysinfo
Simple cli application for getting system info. Located [here](userspace/applications/sysinfo).
### Lua
A ported lua interpreter. Located [here](userspace/applications/lua).
### Cat
Simple application for printing files. Located [here](userspace/applications/cat).
### Power
Simple application for powering off / rebooting the PC. Located [here](userspace/applications/power).
### Doom
Doom, ported with the doomgeneric project. Located [here](userspace/applications/doom).
