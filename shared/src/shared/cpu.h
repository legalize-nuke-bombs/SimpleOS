//
// Created by nikita on 09.12.2026.
//

#pragma once

#include "types.h"

void cpu_outw(uint16_t port, uint16_t val);
void cpu_outb(uint16_t port, uint8_t val);
uint8_t cpu_inb(uint16_t port);

uint16_t cpu_code_selector();

void cpu_cli();
void cpu_sti();
uint64_t cpu_interrupts_disable();
void cpu_interrupts_restore(uint64_t flags);

void cpu_hlt();
_Noreturn void cpu_hard_hlt();

void cpu_div0();

void cpu_pause();

#define CPU_CPUID_MAX_EXTENDED_LEAF 0x80000000
#define CPU_CPUID_EXT_FEATURES_LEAF 0x80000001
#define CPU_CPUID_RDTSCP_FLAG (1U << 27)
#define CPU_CPUID_INVARIANT_TSC_LEAF 0x80000007
#define CPU_CPUID_INVARIANT_TSC_FLAG (1U << 8)

struct cpu_cpuid_result {
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
};
struct cpu_cpuid_result cpu_cpuid(uint32_t leaf, uint32_t subleaf);
bool cpu_supports_rdseed();
bool cpu_supports_rdrand();

#define CPU_FPU_STATE_SIZE 512
#define CPU_FPU_ALIGNMENT 16
void cpu_fpu_configure();
void cpu_fpu_init_default(void *state);
// The buffer must be aligned to 16 bytes.
void cpu_fpu_save(void *state);
void cpu_fpu_restore(const void *state);

void cpu_rdtscp(uint64_t *output, uint32_t *aux);

bool cpu_rdseed(uint64_t *output);
bool cpu_rdrand(uint64_t *output);
