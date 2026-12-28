#include "initramfs_cleaner.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <shared/string.h>


bool initramfs_cleaner_execute(boot_initramfs *initramfs, const char *name) {
    for (uint64_t i = 0; i < initramfs->files_num; i++) {
        boot_initramfs_file *file = &initramfs->files[i];
        if (strcmp_case_soft(file->name, name) != 0) {
            continue;
        }

        bool released = file->data == NULL || memory_free_heaped(&memory_handoff, (void*)file->data);
        if (released) {
            file->data = NULL;
        }
        const bool name_released = file->name == NULL || memory_free_heaped(&memory_handoff, (void*)file->name);
        if (name_released) {
            file->name = NULL;
        }
        released = released && name_released;
        if (!released) {
            printer_print("Boot failed: firmware rejected release of initramfs file: ");
            printer_println(name);
            return false;
        }

        const uint64_t last = initramfs->files_num - 1;
        if (i != last) {
            initramfs->files[i] = initramfs->files[last];
        }
        initramfs->files[last] = (boot_initramfs_file){0};
        initramfs->files_num--;
        return true;
    }
    printer_print("Boot failed: initramfs file disappeared during cleanup: ");
    printer_println(name);
    return false;
}
