//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_VMCMD_RAND_H
#define SIMPLEOS_VMCMD_RAND_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_srandu64(struct vm_process* process, union vm_dvar imm);
void vmcmd_srandi64(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_RAND_H
