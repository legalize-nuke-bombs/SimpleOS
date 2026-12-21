//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_BOOT_SERVICES_QUITTER_H
#define SIMPLEOS_BOOT_SERVICES_QUITTER_H

#include "loader/boot_info/boot_memory_map.h"
#include "core/efi_context.h"

void boot_services_quitter_execute(const efi_context *efi_context, boot_memory_map *memory_map);

#endif //SIMPLEOS_BOOT_SERVICES_QUITTER_H
