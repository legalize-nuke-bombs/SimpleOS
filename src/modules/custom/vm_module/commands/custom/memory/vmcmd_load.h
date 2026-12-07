//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_LOAD_H
#define SIMPLEOS_VMCMD_LOAD_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_load8(struct vm_process* process, union vm_dvar imm);
void vmcmd_load16(struct vm_process* process, union vm_dvar imm);
void vmcmd_load32(struct vm_process* process, union vm_dvar imm);
void vmcmd_load64(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_LOAD_H
