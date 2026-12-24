//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_TASK_H
#define SIMPLEOS_TASK_H

#include <shared/types.h>
#include <shared/elf/elf.h>
#include "task_state.h"
#include "task_resources.h"
#include "api.h"
#include "modules/user/integrity_module/integrity_result.h"
#include "events/event_queue.h"

struct task {
    uint64_t pid;
    char *name;
    struct integrity_result integrity_result;

    uint64_t parent;
    struct elf_image image;
    enum task_state state;

    uint64_t args_num;
    char** args;

    void *stack;
    uint64_t stack_size;
    void *frame;
    void *fpu_state;

    struct task_resources resources;
    // TODO мб стоит создать шаблонную эту структур которая будет создаваться в памяти типо так во первых будут куда легче записи сами о процессах во вторых можно будет ленивую инициализацию делать чтобы процессы которые ни разу эту тему не юзали не жрали под нее память
    // TODO 2 мб вообще стоит сделать типо систему виртуальных файлов и для этих событий и для будущего stdout и отдавать юзерам указатели на файлы
    event_queue event_queue;

    int64_t exit_code;
};

bool task_create(struct task *this, uint64_t pid, const char* name, uint64_t parent, struct elf_image image, struct integrity_result integrity_result, const api *api, uint64_t args_num, const char **args);
void task_destroy(struct task *this);
void task_save_state(struct task *this, void *interrupted_frame);
void* task_prepare_restore(struct task *this);

#endif //SIMPLEOS_TASK_H
