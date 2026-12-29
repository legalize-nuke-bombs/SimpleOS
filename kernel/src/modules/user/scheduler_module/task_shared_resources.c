#include "task_shared_resources.h"


void task_shared_resources_create(struct task_shared_resources *this) {
    *this = (struct task_shared_resources){0};
    service_registry_create(&this->services);
}
void task_shared_resources_destroy(struct task_shared_resources *this) {
    service_registry_destroy(&this->services);
}
bool task_shared_resources_book_tab(struct task_shared_resources *this, const uint64_t pid, const uint64_t tab) {
    if (pid == 0 || tab >= DISPLAY_MODULE_TABS_NUM) {
        return false;
    }

    uint64_t *owner = &this->tab_owners[tab];
    if (*owner != 0 && *owner != pid) {
        return false;
    }
    *owner = pid;
    return true;
}
bool task_shared_resources_release_tab(struct task_shared_resources *this, const uint64_t pid, const uint64_t tab) {
    if (!task_shared_resources_owns_tab(this, pid, tab)) {
        return false;
    }
    this->tab_owners[tab] = 0;
    return true;
}
bool task_shared_resources_owns_tab(const struct task_shared_resources *this, const uint64_t pid, const uint64_t tab) {
    return pid != 0 && tab < DISPLAY_MODULE_TABS_NUM && this->tab_owners[tab] == pid;
}
uint64_t task_shared_resources_get_tab_owner(const struct task_shared_resources *this, const uint64_t tab) {
    return tab < DISPLAY_MODULE_TABS_NUM ? this->tab_owners[tab] : 0;
}
void task_shared_resources_release_all(struct task_shared_resources *this, const uint64_t pid) {
    if (pid == 0) {
        return;
    }
    for (uint64_t tab = 0; tab < DISPLAY_MODULE_TABS_NUM; tab++) {
        if (this->tab_owners[tab] == pid) {
            this->tab_owners[tab] = 0;
        }
    }
    service_registry_release(&this->services, pid);
}
