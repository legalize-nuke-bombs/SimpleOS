//
// Created by nikita on 19.12.2026.
//

#include "task.h"


void task_create(struct task *this, const uint64_t pid, struct elf_image image) {
    *this = (struct task) {
        .state = task_state_ready,
        .pid = pid,
        .image = image
    };
}
void task_destroy(struct task *this) {
    elf_image_destroy(&this->image);
}