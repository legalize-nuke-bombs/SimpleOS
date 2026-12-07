//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_SYSINFO_H
#define SIMPLEOS_VMCMD_SYSINFO_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_sysinfo_allocations(struct vm_process* process, union vm_dvar imm);
void vmcmd_sysinfo_frees(struct vm_process* process, union vm_dvar imm);
void vmcmd_sysinfo_active_allocations(struct vm_process* process, union vm_dvar imm);

#endif //SIMPLEOS_VMCMD_SYSINFO_H
