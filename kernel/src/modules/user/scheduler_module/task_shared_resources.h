#ifndef SIMPLEOS_TASK_SHARED_RESOURCES_H
#define SIMPLEOS_TASK_SHARED_RESOURCES_H

#include <shared/types.h>
#include "modules/core/display_module/display_module_settings.h"

struct task_shared_resources {
    uint64_t tab_owners[DISPLAY_MODULE_TABS_NUM];
};

void task_shared_resources_create(struct task_shared_resources *this);
bool task_shared_resources_book_tab(struct task_shared_resources *this, uint64_t pid, uint64_t tab);
bool task_shared_resources_release_tab(struct task_shared_resources *this, uint64_t pid, uint64_t tab);
bool task_shared_resources_owns_tab(const struct task_shared_resources *this, uint64_t pid, uint64_t tab);
void task_shared_resources_release_all(struct task_shared_resources *this, uint64_t pid);

#endif //SIMPLEOS_TASK_SHARED_RESOURCES_H
