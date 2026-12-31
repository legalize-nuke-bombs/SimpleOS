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
* Recovery console
# Kernel
## Features
* Keyboard support (PS/2)
* Allocator
* Disk module (VFS)
* Protected virtual terminals
* Multitasking
* Secure random module
* Integrity module
* Config support
* Clock module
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
A simple startup application. Located [here](userspace/applications/initd).
### Window manager
A simple window manager. Located [here](userspace/applications/window_manager).
### Vterminal
A simple virtual terminal. Located [here](userspace/applications/vterminal).
### Shell
A simple command shell. Located [here](userspace/applications/shell).
### Hello world
Simple test application. Located [here](userspace/applications/hello_world).
### Sysinfo
Simple system information application. Located [here](userspace/applications/sysinfo).
### Lua
A ported Lua interpreter. Located [here](userspace/applications/lua).
### Cat
A simple cat application. Located [here](userspace/applications/cat).
### Power
A simple power management application. Located [here](userspace/applications/power).
### Process manager
An interactive process inspection application. Located [here](userspace/applications/process_manager).
### Doom
Doom, ported with doomgeneric. Located [here](userspace/applications/doom).
