#include "boot_attempt.h"
#include "framebuffer_loader.h"
#include "initramfs_cleaner.h"
#include "initramfs_loader.h"
#include "kernel_loader.h"
#include "runtime_loader.h"
#include "tsc_calibration.h"


static void boot_attempt_cleanup(boot_info *info, struct elf_image *kernel_image);


bool boot_attempt_execute(const efi_context *efi_context, boot_info *info, struct elf_image *kernel_image) {
    if (!tsc_calibration_measure(efi_context, &info->tsc_frequency) ||
        !runtime_loader_execute(efi_context, &info->runtime) ||
        !initramfs_loader_execute(&info->initramfs) ||
        !kernel_loader_execute(&info->initramfs, kernel_image) ||
        !initramfs_cleaner_execute(&info->initramfs, KERNEL_FILE_NAME) ||
        !framebuffer_loader_execute(efi_context, &info->framebuffer)) {
        boot_attempt_cleanup(info, kernel_image);
        return false;
    }
    return true;
}


static void boot_attempt_cleanup(boot_info *info, struct elf_image *kernel_image) {
    elf_image_destroy(kernel_image);
    initramfs_loader_cleanup(&info->initramfs);
    info->framebuffer = (boot_framebuffer){0};
    info->runtime = (boot_runtime){0};
    info->tsc_frequency = 0;
}
