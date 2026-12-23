#ifndef SIMPLEOS_TASK_RESOURCES_H
#define SIMPLEOS_TASK_RESOURCES_H

#include <shared/tlist.h>
#include "modules/user/disk_module/file.h"
#include "../disk_module/file_seek.h"
#include "modules/user/heap_module/heap_module.h"

TLIST_DEFINE(task_files, file*, MALLOC, FREE);
TLIST_DEFINE(task_allocations, void*, MALLOC, FREE);
TLIST_DEFINE(task_tabs, uint64_t, MALLOC, FREE);

struct task_resources {
    task_files files;
    task_allocations allocations;
    task_tabs tabs;
};

void task_resources_create(struct task_resources *this);
void task_resources_destroy(struct task_resources *this);

uint64_t task_resources_file_open(struct task_resources *this, const char *path);
bool task_resources_file_close(struct task_resources *this, uint64_t fd);
int64_t task_resources_file_read(const struct task_resources *this, uint64_t fd, uint64_t size, void *buffer);
int64_t task_resources_file_seek(const struct task_resources *this, uint64_t fd, int64_t offset, file_seek_origin origin);

void* task_resources_allocate_pages(struct task_resources *this, uint64_t pages_num);
bool task_resources_free_pages(struct task_resources *this, void *ptr);

bool task_resources_book_tab(struct task_resources *this, uint64_t tab);
bool task_resources_release_tab(struct task_resources *this, uint64_t tab);
bool task_resources_has_tab(const struct task_resources *this, uint64_t tab);

#endif //SIMPLEOS_TASK_RESOURCES_H
