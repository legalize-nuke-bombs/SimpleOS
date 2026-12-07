//
// Created by nikita on 07.12.2026.
//

#include "vmcmd_jump.h"


void vmcmd_jump(struct vm_process* process, const union vm_dvar imm) {
    vm_process_set_current_call(process, imm.u64);
}