//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_JUMP_H
#define SIMPLEOS_VMCMD_JUMP_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_jump(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_JUMP_H
