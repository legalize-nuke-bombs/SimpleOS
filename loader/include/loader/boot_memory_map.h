#pragma once

#include <shared/types.h>

typedef enum {
    boot_memory_reserved,
    boot_memory_conventional,
    boot_memory_loader_code,
    boot_memory_loader_data,
    boot_memory_boot_services_code,
    boot_memory_boot_services_data,
    boot_memory_runtime_services_code,
    boot_memory_runtime_services_data,
    boot_memory_unusable,
    boot_memory_acpi_reclaim,
    boot_memory_acpi_nvs,
    boot_memory_mmio,
    boot_memory_mmio_port_space,
    boot_memory_pal_code,
    boot_memory_persistent,
    boot_memory_unaccepted,
} boot_memory_region_type;

typedef struct {
    boot_memory_region_type type;
    uint64_t physical_start;
    uint64_t number_of_pages;
} boot_memory_descriptor;

typedef struct {
    boot_memory_descriptor *descriptors;
    uint64_t descriptors_num;
} boot_memory_map;
