//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_POP_H
#define SIMPLEOS_VMCMD_POP_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_pop8(struct vm_process* process, union vm_dvar imm);
void vmcmd_pop16(struct vm_process* process, union vm_dvar imm);
void vmcmd_pop32(struct vm_process* process, union vm_dvar imm);
void vmcmd_pop64(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_POP_H
