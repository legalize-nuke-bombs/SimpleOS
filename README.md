# About

A simple amd64 operating system created for educational purposes.

![Doom running on SimpleOS](docs/1.png)

![SimpleOS system information](docs/2.png)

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
* Integrity module (BLAKE2b-512 hash allowlist for corruption/version-skew checks, not digital signatures)
* Config support
* Clock module (UEFI-calibrated TSC)
# Userspace
## Libc
### Libc
Ported with picolibc. Located [here](userspace/libs/picolibc).
### SDL3
Located [here](userspace/libs/SDL3).
### BearSSL
Updated to official commit `7bea48e5e850ab4cafbe68d3765cdaba13a86d6f`. Located [here](userspace/libs/BearSSL).
## Applications
### Initd
A startup application that reads A:/initd.conf and launches one executable per line with the specified arguments. Located [here](userspace/applications/initd).
### Window manager
Displays the wallpaper and handles focus in the specified virtual terminal. Located [here](userspace/applications/window_manager).
### Vterminal
Provides a simple terminal screen and line editing in the specified virtual terminal. It currently does not execute entered lines. Located [here](userspace/applications/vterminal).
### Hello world
Simple test application. Located [here](userspace/applications/hello_world).
### Sysinfo
Simple cli application for getting system info. Located [here](userspace/applications/sysinfo).
### Lua
A batch-only lua interpreter using official commit `750892d825210d0b311ead7b6a87956070af3116`. It runs explicit `A:/` scripts and flat `A:/?.lua` modules, without REPL or dynamic libraries. Upstream issues #12/#13 remain unresolved, so only trusted scripts are supported. Located [here](userspace/applications/lua).
### Cat
Simple application for printing files. Located [here](userspace/applications/cat).
### Power
Simple application for powering off / rebooting the PC. Located [here](userspace/applications/power).
### Doom
Doom, ported with doomgeneric and direct SDL rendering. It starts on tab 2 through `initd.conf`; save/load and sound are unsupported. Located [here](userspace/applications/doom).
