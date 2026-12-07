//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_JUMP_H
#define SIMPLEOS_VMCMD_JUMP_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_j(struct vm_process* process, union vm_dvar imm);

void vmcmd_jz8(struct vm_process* process, union vm_dvar imm);
void vmcmd_jz16(struct vm_process* process, union vm_dvar imm);
void vmcmd_jz32(struct vm_process* process, union vm_dvar imm);
void vmcmd_jz64(struct vm_process* process, union vm_dvar imm);

void vmcmd_jnz8(struct vm_process* process, union vm_dvar imm);
void vmcmd_jnz16(struct vm_process* process, union vm_dvar imm);
void vmcmd_jnz32(struct vm_process* process, union vm_dvar imm);
void vmcmd_jnz64(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_JUMP_H
