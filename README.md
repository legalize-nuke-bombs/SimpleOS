# About

A simple amd64 operating system created for educational purposes.

![Doom running on SimpleOS](docs/1.png)

![SimpleOS virtual terminal](docs/2.png)

# Build

Install LLVM, CMake, Ninja and Python 3, then use the existing presets:

```sh
cmake --preset release
cmake --build --preset release
cmake --build --preset release --target deploy
```

Use `debug` for the Debug configuration. The clean image appears in `cmake-build-release/deploy/EFI/BOOT` and can be copied to the same path on the EFI System Partition. Ordinary builds do not touch an external drive.

# Loader
## Features
* Simple initramfs builder
* Recovery console (simple file operations, text editor, etc.)
# Kernel
## Features
* Keyboard support (PS/2)
* Allocator
* Disk module (VFS)
* Protected virtual terminals
* Multitasking
* Secure random module (memory noise, jitter, rdrand, rdseed, fast key erasure, periodic reseed, etc.)
* Integrity module
* Config support
* Clock module (UEFI-calibrated TSC)
# Userspace
## Libc
### Libc
Ported with picolibc. Located [here](userspace/libs/picolibc).
### SDL3
Located [here](userspace/libs/SDL3).
### BearSSL
Located [here](userspace/libs/BearSSL).
## Applications
### Initd
A startup application that reads A:/initd.conf and launches one executable per line with the specified arguments. Located [here](userspace/applications/initd).
### Window manager
Displays the wallpaper, routes input and presents SDL client framebuffers through pipe and shared-memory connections. Located [here](userspace/applications/window_manager).
### Vterminal
Provides a simple terminal screen and line editing, and launches programs with piped stdin, stdout and stderr. Located [here](userspace/applications/vterminal).
### Hello world
Simple test application. Located [here](userspace/applications/hello_world).
### Sysinfo
Simple cli application for getting system info. Located [here](userspace/applications/sysinfo).
### Lua
A ported batch-only lua interpreter with explicit `A:/` scripts and flat `A:/?.lua` modules. Located [here](userspace/applications/lua).
### Cat
Simple application for printing files. Located [here](userspace/applications/cat).
### Power
Simple application for powering off / rebooting the PC. Located [here](userspace/applications/power).
### Doom
Doom, ported with doomgeneric and SDL rendering through the window manager. It starts on tab 2 through `initd.conf`; save/load and sound are unsupported. Located [here](userspace/applications/doom).
