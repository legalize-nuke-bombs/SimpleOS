//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_STORE_H
#define SIMPLEOS_VMCMD_STORE_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_store8(struct vm_process* process, union vm_dvar imm);
void vmcmd_store16(struct vm_process* process, union vm_dvar imm);
void vmcmd_store32(struct vm_process* process, union vm_dvar imm);
void vmcmd_store64(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_STORE_H
