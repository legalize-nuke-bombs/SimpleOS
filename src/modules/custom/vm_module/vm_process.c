//
// Created by nikita on 06.12.2026.
//

#include "vm_process.h"
#include "../../../lib/memory.h"

struct vm_process {

};


struct vm_process* vm_process_create() {
    struct vm_process* this = calloc(sizeof(struct vm_process));
    return this;
}
void vm_process_destroy(struct vm_process* this) {
    free(this);
}