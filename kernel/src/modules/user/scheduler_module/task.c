//
// Created by nikita on 19.12.2026.
//

#include "task.h"


void task_create(struct task *this, const uint64_t pid, const char *name, const struct elf_image image, const struct integrity_result integrity_result) {
    *this = (struct task) {
        .pid = pid,
        .name = name,
        .image = image,
        .state = task_state_ready,
        .integrity_result = integrity_result
    };
}
void task_destroy(struct task *this) {
    elf_image_destroy(&this->image);
}