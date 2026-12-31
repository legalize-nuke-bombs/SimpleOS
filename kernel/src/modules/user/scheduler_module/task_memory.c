#include "task_memory.h"
#include "modules/user/memory_module/memory_module.h"


void task_memory_create(task_memory *this) {
    task_allocations_create(&this->allocations);
    this->memory_used = 0;
}
void task_memory_destroy(task_memory *this) {
    for (uint64_t i = 0; i < task_allocations_count(&this->allocations); i++) {
        memory_module_free_pages(*task_allocations_get(&this->allocations, i));
    }
    task_allocations_destroy(&this->allocations);
    this->memory_used = 0;
}


static int64_t task_memory_find_allocation(const task_memory *this, const void *ptr);
static void task_memory_remove_allocation(task_memory *this, uint64_t index);


bool task_memory_register_allocation(task_memory *this, void *ptr) {
    if (task_memory_find_allocation(this, ptr) >= 0) {
        return false;
    }
    const uint64_t size = memory_module_get_allocation_size(ptr);
    if (size == 0 || size > UINT64_MAX - this->memory_used) {
        return false;
    }
    if (!task_allocations_add(&this->allocations, ptr)) {
        return false;
    }
    this->memory_used += size;
    return true;
}
bool task_memory_free_pages(task_memory *this, void *ptr) {
    const uint64_t size = task_memory_get_allocation_size(this, ptr);
    return size && task_memory_free_pages_range(this, ptr, size);
}
bool task_memory_free_pages_range(task_memory *this, void *ptr, const uint64_t size) {
    if (size == 0 || size > this->memory_used) {
        return false;
    }

    uint64_t cursor = (uint64_t)ptr;
    uint64_t remaining = size;
    while (remaining > 0) {
        const uint64_t extent_size = task_memory_get_allocation_size(this, (void*)cursor);
        if (extent_size == 0 || extent_size > remaining || cursor > UINT64_MAX - extent_size) {
            return false;
        }
        cursor += extent_size;
        remaining -= extent_size;
    }
    if (!memory_module_free_pages_range(ptr, size)) {
        return false;
    }
    this->memory_used -= size;

    const uint64_t begin = (uint64_t)ptr;
    for (int64_t i = (int64_t)task_allocations_count(&this->allocations) - 1; i >= 0; i--) {
        const uint64_t address = (uint64_t)*task_allocations_get(&this->allocations, (uint64_t)i);
        if (address >= begin && address < cursor) {
            task_memory_remove_allocation(this, (uint64_t)i);
        }
    }
    return true;
}
uint64_t task_memory_get_allocation_size(const task_memory *this, void *ptr) {
    const int64_t index = task_memory_find_allocation(this, ptr);
    return index < 0 ? 0 : memory_module_get_allocation_size(ptr);
}


static int64_t task_memory_find_allocation(const task_memory *this, const void *ptr) {
    for (uint64_t i = 0; i < task_allocations_count(&this->allocations); i++) {
        if (*task_allocations_get(&this->allocations, i) == ptr) {
            return (int64_t)i;
        }
    }
    return -1;
}
static void task_memory_remove_allocation(task_memory *this, const uint64_t index) {
    const uint64_t last = task_allocations_count(&this->allocations) - 1;
    if (index != last) {
        task_allocations_set(&this->allocations, index, *task_allocations_get(&this->allocations, last));
    }
    task_allocations_pop_back(&this->allocations);
}
