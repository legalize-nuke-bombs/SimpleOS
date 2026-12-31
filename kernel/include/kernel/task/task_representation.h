#pragma once

#include <shared/types.h>
#include <kernel/task/task_state.h>
#include <kernel/display/display_tabs.h>


#define TASK_NAME_SIZE 64
#define TASK_SERVICE_NAME_SIZE 64


typedef struct task_representation {
    uint64_t pid;
    uint64_t parent_pid;
    char name[TASK_NAME_SIZE];
    enum task_state state;
    const char *trusted_name;
    uint64_t files_count;
    uint64_t memory_used;
    uint64_t image_size;
    uint64_t stack_size;
    char service_name[TASK_SERVICE_NAME_SIZE];
    bool booked_tabs[DISPLAY_MODULE_TABS_NUM];
} task_representation;
