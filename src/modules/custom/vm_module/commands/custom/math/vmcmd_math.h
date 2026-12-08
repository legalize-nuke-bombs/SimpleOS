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






void vmcmd_ltu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_ltu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_ltu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_ltu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_lti8(struct vm_process* process, union vm_dvar imm);
void vmcmd_lti16(struct vm_process* process, union vm_dvar imm);
void vmcmd_lti32(struct vm_process* process, union vm_dvar imm);
void vmcmd_lti64(struct vm_process* process, union vm_dvar imm);

void vmcmd_ltf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_ltf64(struct vm_process* process, union vm_dvar imm);


void vmcmd_leu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_leu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_leu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_leu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_lei8(struct vm_process* process, union vm_dvar imm);
void vmcmd_lei16(struct vm_process* process, union vm_dvar imm);
void vmcmd_lei32(struct vm_process* process, union vm_dvar imm);
void vmcmd_lei64(struct vm_process* process, union vm_dvar imm);

void vmcmd_lef32(struct vm_process* process, union vm_dvar imm);
void vmcmd_lef64(struct vm_process* process, union vm_dvar imm);


void vmcmd_gtu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_gtu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_gtu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_gtu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_gti8(struct vm_process* process, union vm_dvar imm);
void vmcmd_gti16(struct vm_process* process, union vm_dvar imm);
void vmcmd_gti32(struct vm_process* process, union vm_dvar imm);
void vmcmd_gti64(struct vm_process* process, union vm_dvar imm);

void vmcmd_gtf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_gtf64(struct vm_process* process, union vm_dvar imm);


void vmcmd_geu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_geu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_geu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_geu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_gei8(struct vm_process* process, union vm_dvar imm);
void vmcmd_gei16(struct vm_process* process, union vm_dvar imm);
void vmcmd_gei32(struct vm_process* process, union vm_dvar imm);
void vmcmd_gei64(struct vm_process* process, union vm_dvar imm);

void vmcmd_gef32(struct vm_process* process, union vm_dvar imm);
void vmcmd_gef64(struct vm_process* process, union vm_dvar imm);


void vmcmd_equ8(struct vm_process* process, union vm_dvar imm);
void vmcmd_equ16(struct vm_process* process, union vm_dvar imm);
void vmcmd_equ32(struct vm_process* process, union vm_dvar imm);
void vmcmd_equ64(struct vm_process* process, union vm_dvar imm);

void vmcmd_eqi8(struct vm_process* process, union vm_dvar imm);
void vmcmd_eqi16(struct vm_process* process, union vm_dvar imm);
void vmcmd_eqi32(struct vm_process* process, union vm_dvar imm);
void vmcmd_eqi64(struct vm_process* process, union vm_dvar imm);

void vmcmd_eqf32(struct vm_process* process, union vm_dvar imm);
void vmcmd_eqf64(struct vm_process* process, union vm_dvar imm);


void vmcmd_neu8(struct vm_process* process, union vm_dvar imm);
void vmcmd_neu16(struct vm_process* process, union vm_dvar imm);
void vmcmd_neu32(struct vm_process* process, union vm_dvar imm);
void vmcmd_neu64(struct vm_process* process, union vm_dvar imm);

void vmcmd_nei8(struct vm_process* process, union vm_dvar imm);
void vmcmd_nei16(struct vm_process* process, union vm_dvar imm);
void vmcmd_nei32(struct vm_process* process, union vm_dvar imm);
void vmcmd_nei64(struct vm_process* process, union vm_dvar imm);

void vmcmd_nef32(struct vm_process* process, union vm_dvar imm);
void vmcmd_nef64(struct vm_process* process, union vm_dvar imm);



#endif //SIMPLEOS_VMCMD_ADD_H
