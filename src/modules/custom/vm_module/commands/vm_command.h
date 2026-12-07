//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_COMMAND_H
#define SIMPLEOS_VM_COMMAND_H

#include "vm_dvar.h"
#include "vm_imm_type.h"

struct vm_process;

struct vm_command {
    const char *name;
    void (*execute)(struct vm_process *proc, union vm_dvar imm);
    enum vm_imm_type expected_imm;
};

#endif //SIMPLEOS_VM_COMMAND_H
