# SimpleOS

SimpleOS is an educational AMD64 operating system with a UEFI loader, preemptive tasks, native keyboard input and direct framebuffer applications.

![Doom running on SimpleOS](docs/1.png)

![System information on a SimpleOS terminal](docs/2.png)

## Build

Install LLVM 23, CMake 4.0 or newer, Ninja and Python 3. Python is needed only when updating the application hash allowlist.

```sh
cmake --preset debug
cmake --build --preset debug
cmake --build --preset debug --target deploy
```

The Release commands use `release` instead of `debug`. The clean boot image is written to `cmake-build-debug/deploy/EFI/BOOT` or `cmake-build-release/deploy/EFI/BOOT`. Copy that directory to the same `EFI/BOOT` path on a FAT-formatted EFI System Partition. Ordinary builds do not modify the deployment or an external drive.

Gnu-efi is fetched from commit `37cd8f069bde6715eebdc5e38a8f15ee6de5edcf` with SHA-256 verification. No in-source build is supported.

## Boot and applications

Every regular file beside `BOOTX64.EFI` becomes a flat, read-only `A:` file in memory. There are no `B:` or `C:` filesystems. The kernel starts `A:/initd.elf`; `initd` reads `A:/initd.conf` and launches one program with arguments per line. The default configuration starts the wallpaper on tab 0, Doom on tab 2 and line-editing terminals on tabs 3–7. Tab 1 contains kernel logs. Ctrl+Alt+F1 through F8 select tabs 0–7.

Vterminal currently provides only its screen and line editor; entered lines are not executed. There is no shell, and stdin/stdout/stderr deliberately return errors until a replacement is designed. Program invocations below are `initd.conf` entries, not terminal commands.

`kernel/data/config.ini` supports `init` (the initial program), `block_untrusted` (false by default), `pit_frequency` (19–10000 Hz, default 100) and `random_reseed_interval` (1–86400 seconds, default 60). The random module combines RAM noise, timer jitter, RDRAND and RDSEED, and uses monotonic clock deadlines for periodic reseeding.

## Application hash allowlist

`signatures.ini` is a BLAKE2b-512 hash allowlist, not a digital-signature or pre-boot authentication system. Values after the hashes are display labels. Someone able to edit the ESP can change applications, policy and allowlist together.

After changing a Release application, regenerate the hashes from its final deployed bytes and explicitly update the tracked manifest:

```sh
py -3 kernel/tools/signatures-update.py cmake-build-release/deploy/EFI/BOOT
cmake -E copy cmake-build-release/deploy/EFI/BOOT/signatures.ini kernel/data/signatures.ini
```

This is intentionally a manual operation. Debug images normally differ from the Release manifest, and `block_untrusted=false` permits them.

## Libraries

Picolibc 1.8.12, SDL 3.4.22, Monocypher, dlmalloc, buddy_alloc and other small vendored components live under their owning directories. [BearSSL](userspace/libs/BearSSL) v0.6 currently compiles only the ChaCha20 and Poly1305 primitives used by the wallpaper loader; the complete upstream source remains intact.

## Lua

The [Lua port](userspace/applications/lua) uses official upstream commit `750892d825210d0b311ead7b6a87956070af3116`, containing the applicable fixes from the 5.5.1 bug list through #11. It is batch-only and accepts an explicit script through initd, for example `A:/lua.elf A:/smoke.lua`. `require("mymod")` resolves through flat `A:/?.lua`; dotted modules, dynamic libraries and the interactive REPL are unsupported. Standard-stream output is unavailable, `os.execute` and temporary-file creation report failure, and `os.clock` measures elapsed monotonic time rather than CPU time.

Upstream issues #12 and #13 at the [Lua 5.5.1 bug list](https://www.lua.org/bugs.html#5.5.1) still have no upstream fixes at this revision. Lua is therefore intended for trusted batch scripts, not adversarial code. Small smoke, stack and regression scripts are deployed under `A:` for testing.

## Doom

[Doom](userspace/applications/doom) uses doomgeneric, direct SDL rendering and native keyboard input. It starts automatically on tab 2 with `A:/doom1.wad`, supports normal play and F10+Y quit, and has no sound, mouse or persistent save/load. See its [SimpleOS port notes](userspace/applications/doom/README.md).
