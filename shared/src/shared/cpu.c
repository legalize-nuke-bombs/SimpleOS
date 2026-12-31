//
// Created by nikita on 09.12.2026.
//

#include "cpu.h"
#include "memory.h"


#define CPU_RFLAGS_IF (1ULL << 9)
#define CPU_CR0_MP (1ULL << 1)
#define CPU_CR0_EM (1ULL << 2)
#define CPU_CR0_TS (1ULL << 3)
#define CPU_CR0_NE (1ULL << 5)
#define CPU_CR4_OSFXSR (1ULL << 9)
#define CPU_CR4_OSXMMEXCPT (1ULL << 10)
#define CPU_FPU_MXCSR_OFFSET 24
#define CPU_FPU_DEFAULT_FCW 0x037F
#define CPU_FPU_DEFAULT_MXCSR 0x1F80
#define CPUID_RDSEED_BIT (1U << 18)
#define CPUID_RDRAND_BIT (1U << 30)


void cpu_outw(const uint16_t port, const uint16_t val) {
    __asm__ volatile("outw %0, %1" : : "a"(val), "Nd"(port) : "memory");
}
void cpu_outb(const uint16_t port, const uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port) : "memory");
}


uint8_t cpu_inb(const uint16_t port) {
    uint8_t val;
    __asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port) : "memory");
    return val;
}


uint16_t cpu_code_selector() {
    uint16_t cs;
    __asm__ volatile("mov %%cs, %0" : "=r"(cs));
    return cs;
}


void cpu_cli() {
    __asm__ volatile("cli" : : : "memory");
}
void cpu_sti() {
    __asm__ volatile("sti" : : : "memory");
}


uint64_t cpu_interrupts_disable() {
    uint64_t flags;
    __asm__ volatile("pushfq; pop %0; cli" : "=r"(flags) : : "memory");
    return flags;
}
void cpu_interrupts_restore(const uint64_t flags) {
    if ((flags & CPU_RFLAGS_IF) == 0) {
        cpu_cli();
    }
    else {
        cpu_sti();
    }
}


void cpu_hlt() {
    __asm__ volatile("hlt" : : : "memory");
}
_Noreturn void cpu_hard_hlt() {
    while (true) {
        __asm__ volatile("cli; hlt" : : : "memory");
    }
}


void cpu_div0() {
    const volatile uint64_t a = 1;
    const volatile uint64_t b = 0;
    volatile uint64_t c = a / b;
}


void cpu_pause() {
    __asm__ volatile("pause");
}


struct cpu_cpuid_result cpu_cpuid(const uint32_t leaf, const uint32_t subleaf) {
    struct cpu_cpuid_result result;
    __asm__ volatile(
        "cpuid"
        : "=a"(result.eax), "=b"(result.ebx), "=c"(result.ecx), "=d"(result.edx)
        : "a"(leaf), "c"(subleaf)
        : "memory"
    );
    return result;
}


bool cpu_supports_rdseed() {
    return cpu_cpuid(0, 0).eax >= 7 &&
           (cpu_cpuid(7, 0).ebx & CPUID_RDSEED_BIT) == CPUID_RDSEED_BIT;
}
bool cpu_supports_rdrand() {
    return cpu_cpuid(0, 0).eax >= 1 &&
           (cpu_cpuid(1, 0).ecx & CPUID_RDRAND_BIT) == CPUID_RDRAND_BIT;
}


void cpu_fpu_configure() {
    uint64_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 = (cr0 | CPU_CR0_MP | CPU_CR0_NE) & ~(CPU_CR0_EM | CPU_CR0_TS);
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0) : "memory");

    uint64_t cr4;
    __asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= CPU_CR4_OSFXSR | CPU_CR4_OSXMMEXCPT;
    __asm__ volatile("mov %0, %%cr4" : : "r"(cr4) : "memory");
}
void cpu_fpu_init_default(void *state) {
    if (state == nullptr) {
        return;
    }
    memset(state, 0, CPU_FPU_STATE_SIZE);
    *(uint16_t*)state = CPU_FPU_DEFAULT_FCW;
    *(uint32_t*)((uint8_t*)state + CPU_FPU_MXCSR_OFFSET) = CPU_FPU_DEFAULT_MXCSR;
}
void cpu_fpu_save(void *state) {
    if (state == nullptr) {
        return;
    }
    __asm__ volatile("fxsave64 %0" : "=m"(*(uint8_t (*)[CPU_FPU_STATE_SIZE])state) : : "memory");
}
void cpu_fpu_restore(const void *state) {
    if (state == nullptr) {
        return;
    }
    __asm__ volatile("fxrstor64 %0" : : "m"(*(const uint8_t (*)[CPU_FPU_STATE_SIZE])state) : "memory");
}


void cpu_rdtscp(uint64_t *output, uint32_t *aux) {
    if (output == nullptr) {
        return;
    }
    uint32_t lo;
    uint32_t hi;
    uint32_t ecx;
    __asm__ volatile("rdtscp" : "=a"(lo), "=d"(hi), "=c"(ecx) : : "memory");
    if (aux) {
        *aux = ecx;
    }
    *output = ((uint64_t)hi << 32) | lo;
}


bool cpu_rdseed(uint64_t *output) {
    if (output == nullptr) {
        return false;
    }
    uint8_t ok;
    __asm__ volatile("rdseed %0; setc %1" : "=r"(*output), "=qm"(ok) : : "cc");
    return ok;
}
bool cpu_rdrand(uint64_t *output) {
    if (output == nullptr) {
        return false;
    }
    uint8_t ok;
    __asm__ volatile("rdrand %0; setc %1" : "=r"(*output), "=qm"(ok) : : "cc");
    return ok;
}
