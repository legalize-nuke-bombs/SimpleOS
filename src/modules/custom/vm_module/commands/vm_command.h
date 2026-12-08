//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_COMMAND_H
#define SIMPLEOS_VM_COMMAND_H

#include "vm_dvar.h"
#include "vm_imm_type.h"

struct vm_process;

struct vm_command {
    void (*execute)(struct vm_process *proc, union vm_dvar imm);
    uint32_t cost;
    enum vm_imm_type expected_imm;
    const char *name;
};

#endif //SIMPLEOS_VM_COMMAND_H
