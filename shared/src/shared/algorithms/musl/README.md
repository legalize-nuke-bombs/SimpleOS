# musl qsort

Source: `src/stdlib/qsort.c` from musl 1.2.6, https://musl.libc.org/releases/musl-1.2.6.tar.gz. The original MIT license and copyright notice are retained in `qsort.c`.

Included official fixes from https://www.openwall.com/lists/musl/2026/04/10/3/1: `228da39e38c1cae13cbe637e771412c1984dba5d`, `b3291b9a9f77f1f993d2b4f8c68a26cf09221ae7` and `5122f9f3c99fee366167c5de98b31546312921ab`.

SimpleOS integration changes: use `<stddef.h>` and `<shared/memory.h>`, map `ntz` to the 64-bit `__builtin_ctzll` on AMD64, and omit the unused `qsort_r` weak alias. `qsort_r.h` declares the internal entry point; `shared/algorithms.c` adapts the project comparator. Keep the upstream algorithm unchanged when updating and reapply only these integration changes plus relevant upstream fixes.
