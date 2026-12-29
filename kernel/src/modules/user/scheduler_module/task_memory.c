#include "task_memory.h"
#include "modules/user/memory_module/memory_module.h"


void task_memory_create(task_memory *this) {
    task_allocations_create(&this->allocations);
}
void task_memory_destroy(task_memory *this) {
    for (int64_t i = (int64_t)task_allocations_count(&this->allocations) - 1; i >= 0; i--) {
        memory_module_free_pages(*task_allocations_get(&this->allocations, (uint64_t)i));
    }
    task_allocations_destroy(&this->allocations);
}


void* task_memory_allocate_pages(task_memory *this, const uint64_t pages_num) {
    // User allocations are always zeroed before becoming visible to the task.
    void *ptr = memory_module_allocate_pages(pages_num, true);
    if (ptr == NULL) {
        return NULL;
    }
    if (!task_allocations_add(&this->allocations, ptr)) {
        memory_module_free_pages(ptr);
        return NULL;
    }
    return ptr;
}
bool task_memory_free_pages(task_memory *this, void *ptr) {
    for (uint64_t i = 0; i < task_allocations_count(&this->allocations); i++) {
        if (*task_allocations_get(&this->allocations, i) != ptr) {
            continue;
        }
        if (!memory_module_free_pages(ptr)) {
            return false;
        }

        const uint64_t last = task_allocations_count(&this->allocations) - 1;
        if (i != last) {
            task_allocations_set(&this->allocations, i, *task_allocations_get(&this->allocations, last));
        }
        task_allocations_pop_back(&this->allocations);
        return true;
    }
    return false;
}
