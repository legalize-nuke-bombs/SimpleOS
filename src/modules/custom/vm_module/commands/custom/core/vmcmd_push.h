//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_STACK_H
#define SIMPLEOS_VMCMD_STACK_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_pushu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_pushu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_pushu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_pushu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_pushi8(struct vm_process* process, union vm_dvar imm);
void vmcmd_pushi16(struct vm_process* process, union vm_dvar imm);
void vmcmd_pushi32(struct vm_process* process, union vm_dvar imm);
void vmcmd_pushi64(struct vm_process* process, union vm_dvar imm);

void vmcmd_pushf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_pushf64(struct vm_process* process, union vm_dvar imm);


#endif //SIMPLEOS_VMCMD_STACK_H
