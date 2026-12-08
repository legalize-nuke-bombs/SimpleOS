//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_VMCMD_SYSPRINT_H
#define SIMPLEOS_VMCMD_SYSPRINT_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_sysprint8(struct vm_process* process, union vm_dvar imm);

void vmcmd_sysflush(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_SYSPRINT_H
