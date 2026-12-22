#include "task.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/string.h>

void task_create(struct task *this, const uint64_t pid, const char *name, const struct elf_image image, const struct integrity_result integrity_result, const uint64_t args_num, const char** args) {
    char* copied_name = name ? strdup(name, heap_module_allocate) : NULL;

    char** copied_args = NULL;
    if (args_num > 0 && args != NULL) {
        copied_args = CALLOC(args_num * sizeof(char*));
        if (copied_args) {
            for (uint64_t i = 0; i < args_num; i++) {
                if (args[i]) {
                    copied_args[i] = strdup(args[i], heap_module_allocate);
                    if (!copied_args[i]) {
                        for (uint64_t j = 0; j < i; j++) {
                            FREE(copied_args[j]);
                        }
                        FREE(copied_args);
                        copied_args = NULL;
                        break;
                    }
                }
            }
        }
    }

    *this = (struct task) {
        .pid = pid,
        .name = copied_name,
        .image = image,
        .state = task_state_ready,
        .integrity_result = integrity_result,
        .args_num = copied_args ? args_num : 0,
        .args = copied_args,
    };
}

void task_destroy(struct task *this) {
    if (this->name) {
        FREE(this->name);
        this->name = NULL;
    }

    if (this->args) {
        for (uint64_t i = 0; i < this->args_num; i++) {
            FREE(this->args[i]);
        }
        FREE(this->args);
        this->args = NULL;
        this->args_num = 0;
    }

    elf_image_destroy(&this->image);
}
