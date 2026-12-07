//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_CALL_H
#define SIMPLEOS_VM_CALL_H

#include "../../../../lib/types.h"
#include "vm_dvar.h"

struct vm_call {
    uint64_t command;
    union vm_dvar imm;
};

#endif //SIMPLEOS_VM_CALL_H
