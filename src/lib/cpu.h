//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_CPU_H
#define SIMPLEOS_CPU_H

#include "types.h"

void cpu_outw(uint16_t port, uint16_t val);

uint16_t cpu_code_selector();

void cpu_cli();
void cpu_sti();

void cpu_hlt();
void cpu_hard_hlt();

void cpu_div0();

#endif //SIMPLEOS_CPU_H
