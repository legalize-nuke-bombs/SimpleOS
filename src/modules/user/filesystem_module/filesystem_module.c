//
// Created by nikita on 06.12.2026.
//

#include "filesystem_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "modules/user/memory_module/memory_module.h"
#include "../../../lib/memory.h"
#include "../../../lib/string.h"
#include "modules/user/memory_module/mpage.h"


static void filesystem_module_on_create();
static void filesystem_module_on_destroy();
const struct user_module_vtable filesystem_module_vtable = {
    .base.name = "filesystem",
    .base.on_create = filesystem_module_on_create,
    .base.on_destroy = filesystem_module_on_destroy,
    MODULE_DEPS(&memory_module)
};
struct filesystem_module {
    struct user_module base;
    struct disk_driver *drivers;
    uint64_t drivers_paged_capacity;
    uint64_t drivers_capacity;
} filesystem_module;


static void filesystem_module_on_create() {

}
static void filesystem_module_on_destroy() {
    if (filesystem_module.drivers) {
        memory_module_free_pages(filesystem_module.drivers, filesystem_module.drivers_paged_capacity);
    }
}


static bool filesystem_module_parse_file_path(char *fpath, uint64_t *index, char **rpath) {
    if (strlen(fpath) < 4) {
        return false;
    }
    const char letter = fpath[0];
    const char sep1 = fpath[1];
    const char sep2 = fpath[2];
    if (letter < 'A' || letter > 'Z' || sep1 != ':' || sep2 != '/') {
        return false;
    }
    *index = (letter - 'A');
    *rpath = fpath + 3;
    return true;
}

static bool filesystem_module_try_get_driver(uint64_t index, struct disk_driver *driver) {
    if (index >= filesystem_module.drivers_capacity) {
        return false;
    }
    const struct disk_driver tmp = filesystem_module.drivers[index];
    if (disk_driver_is_empty(&tmp)) {
        return false;
    }
    *driver = tmp;
    return true;
}


bool filesystem_module_get_file_size(char *path, uint64_t *size) {
    uint64_t index;
    char *rpath;
    struct disk_driver driver;
    if (!filesystem_module_parse_file_path(path, &index, &rpath) || !filesystem_module_try_get_driver(index, &driver)) {
        return false;
    }
    return driver.size(rpath, size);
}
bool filesystem_module_read_file(char *path, void *buffer, const uint64_t len) {
    uint64_t index;
    char *rpath;
    struct disk_driver driver;
    if (!filesystem_module_parse_file_path(path, &index, &rpath) || !filesystem_module_try_get_driver(index, &driver)) {
        return false;
    }
    return driver.read(rpath, buffer, len);
}


void filesystem_module_set_disk_driver(const uint64_t index, const struct disk_driver driver) {
    if (!disk_driver_is_valid(&driver)) {
        PANIC(filesystem_module_vtable.base.name, "Invalid disk driver passed");
        return;
    }
    while (index >= filesystem_module.drivers_capacity) {
        const uint64_t new_paged_capacity = filesystem_module.drivers_paged_capacity == 0 ? 1 : 2 * filesystem_module.drivers_paged_capacity;
        const uint64_t new_capacity = new_paged_capacity * MPAGE_SIZE / sizeof(struct disk_driver);
        struct disk_driver *new_drivers = memory_module_reserve_pages(new_paged_capacity);
        if (new_drivers == NULL) {
            PANIC(filesystem_module_vtable.base.name, "Out of memory");
            return;
        }
        memset(new_drivers, 0, new_paged_capacity * MPAGE_SIZE);
        if (filesystem_module.drivers) {
            memcpy(new_drivers, filesystem_module.drivers, filesystem_module.drivers_capacity * sizeof(struct disk_driver));
            memory_module_free_pages(filesystem_module.drivers, filesystem_module.drivers_paged_capacity);
        }
        filesystem_module.drivers = new_drivers;
        filesystem_module.drivers_paged_capacity = new_paged_capacity;
        filesystem_module.drivers_capacity = new_capacity;
    }
    if (!disk_driver_is_empty(&filesystem_module.drivers[index])) {
        PANIC(filesystem_module_vtable.base.name, "Disk drivers conflict");
        return;
    }
    filesystem_module.drivers[index] = driver;
}
void filesystem_module_drop_disk_driver(uint64_t index, struct disk_driver driver) {
    if (!disk_driver_is_valid(&driver)) {
        PANIC(filesystem_module_vtable.base.name, "Invalid disk driver passed");
        return;
    }
    if (index >= filesystem_module.drivers_capacity) {
        PANIC(filesystem_module_vtable.base.name, "Invalid disk index passed");
        return;
    }
    const struct disk_driver tmp = filesystem_module.drivers[index];
    if (!disk_driver_equal(&tmp, &driver)) {
        PANIC(filesystem_module_vtable.base.name, "Bad access")
        return;
    }
    filesystem_module.drivers[index] = disk_driver_empty;
}