#ifndef SIMPLEOS_LOADER_BOOT_INFO_RUNTIME_H
#define SIMPLEOS_LOADER_BOOT_INFO_RUNTIME_H

#include <shared/types.h>

#define BOOT_RESET_COLD 0
#define BOOT_RESET_WARM 1
#define BOOT_RESET_SHUTDOWN 2

typedef uint64_t (__attribute__((ms_abi)) *boot_reset_system)(
    uint32_t type,
    uint64_t status,
    uint64_t data_size,
    char16_t *data
);

typedef struct {
    boot_reset_system reset_system;
} boot_runtime;

#endif
