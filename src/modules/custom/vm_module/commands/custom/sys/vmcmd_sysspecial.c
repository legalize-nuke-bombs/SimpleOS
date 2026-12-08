//
// Created by nikita on 08.12.2026.
//

#include "vmcmd_sysspecial.h"



void vmcmd_syscrash(struct vm_process* process, union vm_dvar imm) {
    const volatile uint64_t a = 1;
    const volatile uint64_t b = 0;
    volatile uint64_t c = a / b;
}