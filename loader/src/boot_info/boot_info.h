#pragma once

#include <shared/types.h>
#include "boot_framebuffer.h"
#include "boot_initramfs.h"
#include "boot_memory_map.h"
#include "boot_runtime.h"

#define BOOT_INFO_MAGIC 0x53494D504C454F53ULL
#define BOOT_INFO_VERSION 4

typedef struct {
    uint64_t magic;
    uint32_t version;
    boot_framebuffer framebuffer;
    boot_initramfs initramfs;
    boot_memory_map memory_map;
    boot_runtime runtime;
    uint64_t tsc_frequency;
} boot_info;
