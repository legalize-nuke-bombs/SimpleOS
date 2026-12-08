//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VMCMD_ADD_H
#define SIMPLEOS_VMCMD_ADD_H

#include "../../../process/vm_process.h"
#include "../../vm_dvar.h"

void vmcmd_addu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_addu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_addu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_addu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_addi8(struct vm_process* process, union vm_dvar imm);
void vmcmd_addi16(struct vm_process* process, union vm_dvar imm);
void vmcmd_addi32(struct vm_process* process, union vm_dvar imm);
void vmcmd_addi64(struct vm_process* process, union vm_dvar imm);

void vmcmd_addf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_addf64(struct vm_process* process, union vm_dvar imm);







void vmcmd_subu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_subu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_subu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_subu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_subi8(struct vm_process* process, union vm_dvar imm);
void vmcmd_subi16(struct vm_process* process, union vm_dvar imm);
void vmcmd_subi32(struct vm_process* process, union vm_dvar imm);
void vmcmd_subi64(struct vm_process* process, union vm_dvar imm);

void vmcmd_subf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_subf64(struct vm_process* process, union vm_dvar imm);




void vmcmd_mulu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_mulu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_mulu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_mulu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_muli8(struct vm_process* process, union vm_dvar imm);
void vmcmd_muli16(struct vm_process* process, union vm_dvar imm);
void vmcmd_muli32(struct vm_process* process, union vm_dvar imm);
void vmcmd_muli64(struct vm_process* process, union vm_dvar imm);

void vmcmd_mulf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_mulf64(struct vm_process* process, union vm_dvar imm);






void vmcmd_divu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_divu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_divu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_divu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_divi8(struct vm_process* process, union vm_dvar imm);
void vmcmd_divi16(struct vm_process* process, union vm_dvar imm);
void vmcmd_divi32(struct vm_process* process, union vm_dvar imm);
void vmcmd_divi64(struct vm_process* process, union vm_dvar imm);

void vmcmd_divf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_divf64(struct vm_process* process, union vm_dvar imm);





void vmcmd_modu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_modu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_modu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_modu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_modi8(struct vm_process* process, union vm_dvar imm);
void vmcmd_modi16(struct vm_process* process, union vm_dvar imm);
void vmcmd_modi32(struct vm_process* process, union vm_dvar imm);
void vmcmd_modi64(struct vm_process* process, union vm_dvar imm);


#endif //SIMPLEOS_VMCMD_ADD_H
