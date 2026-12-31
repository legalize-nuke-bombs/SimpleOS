#include "tab_registry.h"
#include <kernel/display/display_tabs.h>


typedef struct tab_registry {
    uint64_t owners[DISPLAY_MODULE_TABS_NUM];
} tab_registry;
static tab_registry registry;


void tab_registry_create() {
    registry = (tab_registry){0};
}
void tab_registry_destroy() {
    registry = (tab_registry){0};
}


bool tab_registry_book(const uint64_t pid, const uint64_t tab) {
    if (pid == 0 || tab >= DISPLAY_MODULE_TABS_NUM || tab == DISPLAY_MODULE_KERNEL_TAB) {
        return false;
    }

    uint64_t *owner = &registry.owners[tab];
    if (*owner && *owner != pid) {
        return false;
    }
    *owner = pid;
    return true;
}
bool tab_registry_release(const uint64_t pid, const uint64_t tab) {
    if (!tab_registry_owns(pid, tab)) {
        return false;
    }
    registry.owners[tab] = 0;
    return true;
}
bool tab_registry_owns(const uint64_t pid, const uint64_t tab) {
    return pid != 0 && tab < DISPLAY_MODULE_TABS_NUM && registry.owners[tab] == pid;
}
uint64_t tab_registry_get_owner(const uint64_t tab) {
    return tab < DISPLAY_MODULE_TABS_NUM ? registry.owners[tab] : 0;
}
void tab_registry_get_booked_tabs(const uint64_t pid, bool tabs[DISPLAY_MODULE_TABS_NUM]) {
    if (tabs == nullptr) {
        return;
    }
    for (uint64_t tab = 0; tab < DISPLAY_MODULE_TABS_NUM; tab++) {
        tabs[tab] = pid != 0 && registry.owners[tab] == pid;
    }
}
void tab_registry_release_all(const uint64_t pid) {
    if (pid == 0) {
        return;
    }
    for (uint64_t tab = 0; tab < DISPLAY_MODULE_TABS_NUM; tab++) {
        if (registry.owners[tab] == pid) {
            tab_registry_release(pid, tab);
        }
    }
}
