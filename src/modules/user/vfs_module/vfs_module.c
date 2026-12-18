//
// Created by nikita on 18.12.2026.
//

#include "vfs_module.h"
#include "modules/user/filesystem_module/filesystem_module.h"
#include "../../../lib/string.h"
#include "../../../lib/memory.h"
#include "lib/math.h"


static void vfs_module_on_create();
static void vfs_module_on_destroy();
const struct user_module_vtable vfs_module_vtable = {
    .base.name = "vfs",
    .base.on_create = vfs_module_on_create,
    .base.on_destroy = vfs_module_on_destroy,
    MODULE_DEPS(&filesystem_module),
};
struct vfs_module {
    struct user_module base;
} vfs_module;






static const uint8_t demo_bin[] = {
#embed "../../../../cmake-build-release/applications/demo/demo.elf"
};
static const uint8_t div0_bin[] = {
#embed "../../../../cmake-build-release/applications/div0/div0.elf"
};
static const uint8_t hello_world_bin[] = {
#embed "../../../../cmake-build-release/applications/hello_world/hello_world.elf"
};
static const uint8_t inf_bin[] = {
#embed "../../../../cmake-build-release/applications/inf/inf.elf"
};

typedef struct {
    const char *name;
    const uint8_t *data;
    uint64_t size;
} embed_file;

#define FILE_ENTRY(id) { #id ".elf", id##_bin, sizeof(id##_bin) }
static const embed_file files[] = {
    FILE_ENTRY(demo),
    FILE_ENTRY(div0),
    FILE_ENTRY(hello_world),
    FILE_ENTRY(inf),
};
static const uint64_t files_count = sizeof(files) / sizeof(embed_file);



static bool vfs_size(const char *path, uint64_t *size) {
    for (uint64_t i = 0; i < files_count; i++) {
        const embed_file file = files[i];
        if (strcmp(file.name, path) != 0) {
            continue;
        }
        *size = file.size;
        return true;
    }
    return false;
}
static bool vfs_read(const char *path, void *buffer, const uint64_t len) {
    for (uint64_t i = 0; i < files_count; i++) {
        const embed_file file = files[i];
        if (strcmp(file.name, path) != 0) {
            continue;
        }
        memcpy(buffer, file.data, minu64(file.size, len));
        return true;
    }
    return false;
}
static const struct disk_driver vfs_driver = {
    .size = vfs_size,
    .read = vfs_read
};
const uint64_t VFS_DISK_INDEX = 'V' - 'A';


static void vfs_module_on_create() {
    filesystem_module_set_disk_driver(VFS_DISK_INDEX, vfs_driver);
}
static void vfs_module_on_destroy() {
    filesystem_module_drop_disk_driver(VFS_DISK_INDEX, vfs_driver);
}