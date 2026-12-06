//
// Created by nikita on 06.12.2026.
//

#include "vm_process.h"
#include "../../../lib/memory.h"
#include "../../../lib/string.h"

struct vm_process {
    const char16_t *name;
};


struct vm_process* vm_process_create(const char16_t *name, const char *script) {
    struct vm_process* this = calloc(sizeof(struct vm_process));
    this->name = strdup16(name);
    return this;
}
void vm_process_destroy(struct vm_process* this) {
    free(this);
}