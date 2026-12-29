//
// Created by nikita on 09.12.2026.
//

#include "interruption_handler_module.h"
#include <shared/types.h>
#include <shared/limits.h>
#include <shared/cpu.h>
#include <shared/memory.h>
#include <shared/string.h>
#include "modules/core/panic_module/panic_module.h"


#define IDT_GATE_64_INTERRUPT_DPL0 0x8E
#define IDT_OFFSET_MIDDLE_SHIFT 16
#define IDT_OFFSET_HIGH_SHIFT 32


// CPU-defined 16-byte AMD64 IDT gate. packed prevents compiler padding between fields.
struct idt_entry {
    uint16_t offset_low;      // Raw handler address, bits 0-15.
    uint16_t selector;        // Code-segment selector used when entering the handler.
    uint8_t ist;              // TSS Interrupt Stack Table index; 0 keeps the current stack.
    uint8_t attributes;       // Present bit, privilege level and gate type.
    uint16_t offset_middle;   // Raw handler address, bits 16-31.
    uint32_t offset_high;     // Raw handler address, bits 32-63.
    uint32_t reserved;        // Must be zero.
} __attribute__((packed));

// Memory operand expected by lidt.
struct idt_descriptor {
    uint16_t limit;           // IDT size in bytes minus one.
    uint64_t base;            // Virtual address of the first IDT entry.
} __attribute__((packed));

_Static_assert(sizeof(struct idt_entry) == 16, "Invalid IDT entry size");
_Static_assert(sizeof(struct idt_descriptor) == 10, "Invalid IDT descriptor size");


// Each vector needs a distinct raw entry so its number can be passed to the common dispatcher.
// ERROR_CODE marks exceptions for which the CPU pushes an error code onto the stack.
// The compiler needs the matching function signature to remove that code before the final iretq.
#define INTERRUPTION_VECTORS(NO_ERROR_CODE, ERROR_CODE) \
    NO_ERROR_CODE(0) \
    NO_ERROR_CODE(1) \
    NO_ERROR_CODE(2) \
    NO_ERROR_CODE(3) \
    NO_ERROR_CODE(4) \
    NO_ERROR_CODE(5) \
    NO_ERROR_CODE(6) \
    NO_ERROR_CODE(7) \
    ERROR_CODE(8) \
    NO_ERROR_CODE(9) \
    ERROR_CODE(10) \
    ERROR_CODE(11) \
    ERROR_CODE(12) \
    ERROR_CODE(13) \
    ERROR_CODE(14) \
    NO_ERROR_CODE(15) \
    NO_ERROR_CODE(16) \
    ERROR_CODE(17) \
    NO_ERROR_CODE(18) \
    NO_ERROR_CODE(19) \
    NO_ERROR_CODE(20) \
    ERROR_CODE(21) \
    NO_ERROR_CODE(22) \
    NO_ERROR_CODE(23) \
    NO_ERROR_CODE(24) \
    NO_ERROR_CODE(25) \
    NO_ERROR_CODE(26) \
    NO_ERROR_CODE(27) \
    NO_ERROR_CODE(28) \
    ERROR_CODE(29) \
    ERROR_CODE(30) \
    NO_ERROR_CODE(31) \
    NO_ERROR_CODE(32) \
    NO_ERROR_CODE(33) \
    NO_ERROR_CODE(34) \
    NO_ERROR_CODE(35) \
    NO_ERROR_CODE(36) \
    NO_ERROR_CODE(37) \
    NO_ERROR_CODE(38) \
    NO_ERROR_CODE(39) \
    NO_ERROR_CODE(40) \
    NO_ERROR_CODE(41) \
    NO_ERROR_CODE(42) \
    NO_ERROR_CODE(43) \
    NO_ERROR_CODE(44) \
    NO_ERROR_CODE(45) \
    NO_ERROR_CODE(46) \
    NO_ERROR_CODE(47) \
    NO_ERROR_CODE(48) \
    NO_ERROR_CODE(49) \
    NO_ERROR_CODE(50) \
    NO_ERROR_CODE(51) \
    NO_ERROR_CODE(52) \
    NO_ERROR_CODE(53) \
    NO_ERROR_CODE(54) \
    NO_ERROR_CODE(55) \
    NO_ERROR_CODE(56) \
    NO_ERROR_CODE(57) \
    NO_ERROR_CODE(58) \
    NO_ERROR_CODE(59) \
    NO_ERROR_CODE(60) \
    NO_ERROR_CODE(61) \
    NO_ERROR_CODE(62) \
    NO_ERROR_CODE(63) \
    NO_ERROR_CODE(64) \
    NO_ERROR_CODE(65) \
    NO_ERROR_CODE(66) \
    NO_ERROR_CODE(67) \
    NO_ERROR_CODE(68) \
    NO_ERROR_CODE(69) \
    NO_ERROR_CODE(70) \
    NO_ERROR_CODE(71) \
    NO_ERROR_CODE(72) \
    NO_ERROR_CODE(73) \
    NO_ERROR_CODE(74) \
    NO_ERROR_CODE(75) \
    NO_ERROR_CODE(76) \
    NO_ERROR_CODE(77) \
    NO_ERROR_CODE(78) \
    NO_ERROR_CODE(79) \
    NO_ERROR_CODE(80) \
    NO_ERROR_CODE(81) \
    NO_ERROR_CODE(82) \
    NO_ERROR_CODE(83) \
    NO_ERROR_CODE(84) \
    NO_ERROR_CODE(85) \
    NO_ERROR_CODE(86) \
    NO_ERROR_CODE(87) \
    NO_ERROR_CODE(88) \
    NO_ERROR_CODE(89) \
    NO_ERROR_CODE(90) \
    NO_ERROR_CODE(91) \
    NO_ERROR_CODE(92) \
    NO_ERROR_CODE(93) \
    NO_ERROR_CODE(94) \
    NO_ERROR_CODE(95) \
    NO_ERROR_CODE(96) \
    NO_ERROR_CODE(97) \
    NO_ERROR_CODE(98) \
    NO_ERROR_CODE(99) \
    NO_ERROR_CODE(100) \
    NO_ERROR_CODE(101) \
    NO_ERROR_CODE(102) \
    NO_ERROR_CODE(103) \
    NO_ERROR_CODE(104) \
    NO_ERROR_CODE(105) \
    NO_ERROR_CODE(106) \
    NO_ERROR_CODE(107) \
    NO_ERROR_CODE(108) \
    NO_ERROR_CODE(109) \
    NO_ERROR_CODE(110) \
    NO_ERROR_CODE(111) \
    NO_ERROR_CODE(112) \
    NO_ERROR_CODE(113) \
    NO_ERROR_CODE(114) \
    NO_ERROR_CODE(115) \
    NO_ERROR_CODE(116) \
    NO_ERROR_CODE(117) \
    NO_ERROR_CODE(118) \
    NO_ERROR_CODE(119) \
    NO_ERROR_CODE(120) \
    NO_ERROR_CODE(121) \
    NO_ERROR_CODE(122) \
    NO_ERROR_CODE(123) \
    NO_ERROR_CODE(124) \
    NO_ERROR_CODE(125) \
    NO_ERROR_CODE(126) \
    NO_ERROR_CODE(127) \
    NO_ERROR_CODE(128) \
    NO_ERROR_CODE(129) \
    NO_ERROR_CODE(130) \
    NO_ERROR_CODE(131) \
    NO_ERROR_CODE(132) \
    NO_ERROR_CODE(133) \
    NO_ERROR_CODE(134) \
    NO_ERROR_CODE(135) \
    NO_ERROR_CODE(136) \
    NO_ERROR_CODE(137) \
    NO_ERROR_CODE(138) \
    NO_ERROR_CODE(139) \
    NO_ERROR_CODE(140) \
    NO_ERROR_CODE(141) \
    NO_ERROR_CODE(142) \
    NO_ERROR_CODE(143) \
    NO_ERROR_CODE(144) \
    NO_ERROR_CODE(145) \
    NO_ERROR_CODE(146) \
    NO_ERROR_CODE(147) \
    NO_ERROR_CODE(148) \
    NO_ERROR_CODE(149) \
    NO_ERROR_CODE(150) \
    NO_ERROR_CODE(151) \
    NO_ERROR_CODE(152) \
    NO_ERROR_CODE(153) \
    NO_ERROR_CODE(154) \
    NO_ERROR_CODE(155) \
    NO_ERROR_CODE(156) \
    NO_ERROR_CODE(157) \
    NO_ERROR_CODE(158) \
    NO_ERROR_CODE(159) \
    NO_ERROR_CODE(160) \
    NO_ERROR_CODE(161) \
    NO_ERROR_CODE(162) \
    NO_ERROR_CODE(163) \
    NO_ERROR_CODE(164) \
    NO_ERROR_CODE(165) \
    NO_ERROR_CODE(166) \
    NO_ERROR_CODE(167) \
    NO_ERROR_CODE(168) \
    NO_ERROR_CODE(169) \
    NO_ERROR_CODE(170) \
    NO_ERROR_CODE(171) \
    NO_ERROR_CODE(172) \
    NO_ERROR_CODE(173) \
    NO_ERROR_CODE(174) \
    NO_ERROR_CODE(175) \
    NO_ERROR_CODE(176) \
    NO_ERROR_CODE(177) \
    NO_ERROR_CODE(178) \
    NO_ERROR_CODE(179) \
    NO_ERROR_CODE(180) \
    NO_ERROR_CODE(181) \
    NO_ERROR_CODE(182) \
    NO_ERROR_CODE(183) \
    NO_ERROR_CODE(184) \
    NO_ERROR_CODE(185) \
    NO_ERROR_CODE(186) \
    NO_ERROR_CODE(187) \
    NO_ERROR_CODE(188) \
    NO_ERROR_CODE(189) \
    NO_ERROR_CODE(190) \
    NO_ERROR_CODE(191) \
    NO_ERROR_CODE(192) \
    NO_ERROR_CODE(193) \
    NO_ERROR_CODE(194) \
    NO_ERROR_CODE(195) \
    NO_ERROR_CODE(196) \
    NO_ERROR_CODE(197) \
    NO_ERROR_CODE(198) \
    NO_ERROR_CODE(199) \
    NO_ERROR_CODE(200) \
    NO_ERROR_CODE(201) \
    NO_ERROR_CODE(202) \
    NO_ERROR_CODE(203) \
    NO_ERROR_CODE(204) \
    NO_ERROR_CODE(205) \
    NO_ERROR_CODE(206) \
    NO_ERROR_CODE(207) \
    NO_ERROR_CODE(208) \
    NO_ERROR_CODE(209) \
    NO_ERROR_CODE(210) \
    NO_ERROR_CODE(211) \
    NO_ERROR_CODE(212) \
    NO_ERROR_CODE(213) \
    NO_ERROR_CODE(214) \
    NO_ERROR_CODE(215) \
    NO_ERROR_CODE(216) \
    NO_ERROR_CODE(217) \
    NO_ERROR_CODE(218) \
    NO_ERROR_CODE(219) \
    NO_ERROR_CODE(220) \
    NO_ERROR_CODE(221) \
    NO_ERROR_CODE(222) \
    NO_ERROR_CODE(223) \
    NO_ERROR_CODE(224) \
    NO_ERROR_CODE(225) \
    NO_ERROR_CODE(226) \
    NO_ERROR_CODE(227) \
    NO_ERROR_CODE(228) \
    NO_ERROR_CODE(229) \
    NO_ERROR_CODE(230) \
    NO_ERROR_CODE(231) \
    NO_ERROR_CODE(232) \
    NO_ERROR_CODE(233) \
    NO_ERROR_CODE(234) \
    NO_ERROR_CODE(235) \
    NO_ERROR_CODE(236) \
    NO_ERROR_CODE(237) \
    NO_ERROR_CODE(238) \
    NO_ERROR_CODE(239) \
    NO_ERROR_CODE(240) \
    NO_ERROR_CODE(241) \
    NO_ERROR_CODE(242) \
    NO_ERROR_CODE(243) \
    NO_ERROR_CODE(244) \
    NO_ERROR_CODE(245) \
    NO_ERROR_CODE(246) \
    NO_ERROR_CODE(247) \
    NO_ERROR_CODE(248) \
    NO_ERROR_CODE(249) \
    NO_ERROR_CODE(250) \
    NO_ERROR_CODE(251) \
    NO_ERROR_CODE(252) \
    NO_ERROR_CODE(253) \
    NO_ERROR_CODE(254) \
    NO_ERROR_CODE(255)


static void interruption_handler_module_on_create();
static void interruption_handler_module_on_destroy();
static const uint64_t interruption_handler_addresses[INTERRUPTION_CODES_NUM];


const struct core_module_vtable interruption_handler_module_vtable = {
    .base.name = "interruption_handler",
    .base.on_create = interruption_handler_module_on_create,
    .base.on_destroy = interruption_handler_module_on_destroy,
    MODULE_DEPS(&panic_module)
};
struct interruption_handler_module {
    struct core_module base;
    _Alignas(16) struct idt_entry idt[INTERRUPTION_CODES_NUM];
    uint64_t calls_count[INTERRUPTION_CODES_NUM];
    void (*custom_handlers[INTERRUPTION_CODES_NUM])(const struct interruption_handler_args *args);
} interruption_handler_module;

_Static_assert(_Alignof(struct interruption_handler_module) >= 16, "Invalid IDT alignment");


static void interruption_handler_module_on_create() {
    memset(interruption_handler_module.calls_count, 0, sizeof(interruption_handler_module.calls_count));
    memset(interruption_handler_module.custom_handlers, 0, sizeof(interruption_handler_module.custom_handlers));

    const uint16_t selector = cpu_code_selector();
    for (uint16_t code = 0; code < INTERRUPTION_CODES_NUM; ++code) {
        const uint64_t address = interruption_handler_addresses[code];
        // The handler address is split across three non-contiguous fields of the hardware gate.
        interruption_handler_module.idt[code] = (struct idt_entry){
            .offset_low = address & UINT16_MAX,
            .selector = selector,
            .ist = 0,
            .attributes = IDT_GATE_64_INTERRUPT_DPL0,
            .offset_middle = (address >> IDT_OFFSET_MIDDLE_SHIFT) & UINT16_MAX,
            .offset_high = (address >> IDT_OFFSET_HIGH_SHIFT) & UINT32_MAX,
            .reserved = 0
        };
    }

    const struct idt_descriptor descriptor = {
        .limit = sizeof(interruption_handler_module.idt) - 1,
        .base = (uint64_t)interruption_handler_module.idt
    };
    __asm__ volatile("lidt %0" : : "m"(descriptor) : "memory");
}
static void interruption_handler_module_on_destroy() {
}


bool interruption_handler_module_set_custom_handler(const enum interruption_code code, void (*handler)(const struct interruption_handler_args *args)) {
    const uint32_t index = (uint32_t)code;
    if (index >= INTERRUPTION_CODES_NUM || handler == NULL || interruption_handler_module.custom_handlers[index]) {
        return false;
    }
    interruption_handler_module.custom_handlers[index] = handler;
    return true;
}
bool interruption_handler_module_drop_custom_handler(const enum interruption_code code, void (*handler)(const struct interruption_handler_args *args)) {
    const uint32_t index = (uint32_t)code;
    if (index >= INTERRUPTION_CODES_NUM || handler == NULL || interruption_handler_module.custom_handlers[index] != handler) {
        return false;
    }
    interruption_handler_module.custom_handlers[index] = NULL;
    return true;
}


uint64_t interruption_handler_module_calls_count(const enum interruption_code code) {
    const uint32_t index = (uint32_t)code;
    if (index >= INTERRUPTION_CODES_NUM) {
        return 0;
    }
    return interruption_handler_module.calls_count[index];
}


typedef void *interruption_handler_handle_fn(enum interruption_code code, bool has_error_code, uint64_t error_code, const void *frame, void *interrupted_frame);
static interruption_handler_handle_fn interruption_handler_handle;
// An indirect asm call keeps C-only optimization from discarding the fifth argument and return value.
static interruption_handler_handle_fn *volatile interruption_handler_handle_asm __attribute__((used)) = interruption_handler_handle;
static volatile bool interruption_handler_initial_frame __attribute__((used));


// Common dispatch reached by every generated raw entry.
static __attribute__((noinline)) void *interruption_handler_handle(const enum interruption_code code, const bool has_error_code, const uint64_t error_code, const void *frame, void *interrupted_frame) {
    interruption_handler_module.calls_count[code]++;
    void (*const custom_handler)(const struct interruption_handler_args *args) = interruption_handler_module.custom_handlers[code];
    if (custom_handler == NULL) {
        const uint64_t *const values = frame;
        // Ring0 exceptions leave RSP immediately after RFLAGS. A privilege change also saves RSP and SS there.
        const uint64_t rsp = (values[1] & 3) == 0 ? (uint64_t)(values + 3) : values[3];

        char error_details[64] = "";
        if (has_error_code) {
            snprintf(error_details, sizeof(error_details), "\nError code: %p", (void*)error_code);
        }

        char cr2_details[64] = "";
        if (code == interruption_code_page_fault) {
            uint64_t cr2;
            __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
            snprintf(cr2_details, sizeof(cr2_details), "\nCR2: %p", (void*)cr2);
        }

        PANIC(interruption_handler_module_vtable.base.name,
            "%s\nRIP: %p\nCS: %p\nRFLAGS: %p\nRSP: %p%s%s",
            interruption_code_names[code],
            (void*)values[0], (void*)values[1], (void*)values[2], (void*)rsp,
            error_details, cr2_details
        );
    }
    void *next_frame = interrupted_frame;
    bool next_frame_is_initial = false;
    const struct interruption_handler_args args = {
        .code = code,
        .has_error_code = has_error_code,
        .error_code = error_code,
        .interrupted_frame = interrupted_frame,
        .next_frame = &next_frame,
        .next_frame_is_initial = &next_frame_is_initial,
    };
    custom_handler(&args);
    interruption_handler_initial_frame = next_frame_is_initial;
    return next_frame;
}

// All entries produce the same full frame: 15 GPRs, error/dummy, RIP, CS, RFLAGS.
// A handler may replace the returned frame; the common return restores that frame instead.
__attribute__((naked, sysv_abi, used)) static void interruption_handler_return() {
    __asm__ volatile(
        "cmpb $0, interruption_handler_initial_frame(%rip);"
        "mov %rax, %rsp;"
        "pop %r15;"
        "pop %r14;"
        "pop %r13;"
        "pop %r12;"
        "pop %r11;"
        "pop %r10;"
        "pop %r9;"
        "pop %r8;"
        "pop %rbp;"
        "pop %rdi;"
        "pop %rsi;"
        "pop %rdx;"
        "pop %rcx;"
        "pop %rbx;"
        "pop %rax;"
        "je 3f;"
        "mov 24(%rsp), %r10;"
        "mov %r10, %rcx;"
        "and $0x200, %ecx;"
        "mov %r10, %r11;"
        "btr $9, %r11;"
        "push %r11;"
        "popfq;"
        "mov 8(%rsp), %r11;"
        "mov %r11, 24(%rsp);"
        "mov -80(%rsp), %r10;"
        "mov -88(%rsp), %r11;"
        "lea 24(%rsp), %rsp;"
        "jrcxz 2f;"
        "mov -48(%rsp), %rcx;"
        "sti;"
        "ret;"
        "2: mov -48(%rsp), %rcx;"
        "ret;"
        "3: add $8, %rsp;"
        "iretq;"
    );
}

#define INTERRUPTION_HANDLER_ASM_SAVE_REGISTERS \
    "push %rax;" \
    "push %rbx;" \
    "push %rcx;" \
    "push %rdx;" \
    "push %rsi;" \
    "push %rdi;" \
    "push %rbp;" \
    "push %r8;" \
    "push %r9;" \
    "push %r10;" \
    "push %r11;" \
    "push %r12;" \
    "push %r13;" \
    "push %r14;" \
    "push %r15;"

#define INTERRUPTION_HANDLER_DEFINE_NO_ERROR_CODE(code) \
    static __attribute__((naked, sysv_abi)) void interruption_handler_handle_##code() { \
        __asm__ volatile( \
            "cld;" \
            "pushq $0;" \
            INTERRUPTION_HANDLER_ASM_SAVE_REGISTERS \
            "mov %rsp, %r12;" \
            "mov %r12, %r8;" \
            "lea 128(%r12), %rcx;" \
            "mov $" #code ", %edi;" \
            "xor %esi, %esi;" \
            "xor %edx, %edx;" \
            "and $-16, %rsp;" \
            "call *interruption_handler_handle_asm(%rip);" \
            "jmp interruption_handler_return;" \
        ); \
    }

#define INTERRUPTION_HANDLER_DEFINE_ERROR_CODE(code) \
    static __attribute__((naked, sysv_abi)) void interruption_handler_handle_##code() { \
        __asm__ volatile( \
            "cld;" \
            INTERRUPTION_HANDLER_ASM_SAVE_REGISTERS \
            "mov %rsp, %r12;" \
            "mov %r12, %r8;" \
            "lea 128(%r12), %rcx;" \
            "mov $" #code ", %edi;" \
            "mov $1, %esi;" \
            "mov 120(%r12), %rdx;" \
            "and $-16, %rsp;" \
            "call *interruption_handler_handle_asm(%rip);" \
            "jmp interruption_handler_return;" \
        ); \
    }

INTERRUPTION_VECTORS(INTERRUPTION_HANDLER_DEFINE_NO_ERROR_CODE, INTERRUPTION_HANDLER_DEFINE_ERROR_CODE)

// Vector-indexed addresses let on_create fill every gate without a separate handwritten assignment.
static const uint64_t interruption_handler_addresses[INTERRUPTION_CODES_NUM] = {
#define INTERRUPTION_HANDLER_ADDRESS_NO_ERROR_CODE(code) \
    [code] = (uint64_t)interruption_handler_handle_##code,
#define INTERRUPTION_HANDLER_ADDRESS_ERROR_CODE(code) \
    [code] = (uint64_t)interruption_handler_handle_##code,
    INTERRUPTION_VECTORS(INTERRUPTION_HANDLER_ADDRESS_NO_ERROR_CODE, INTERRUPTION_HANDLER_ADDRESS_ERROR_CODE)
};

#undef INTERRUPTION_HANDLER_DEFINE_NO_ERROR_CODE
#undef INTERRUPTION_HANDLER_DEFINE_ERROR_CODE
#undef INTERRUPTION_HANDLER_ASM_SAVE_REGISTERS
#undef INTERRUPTION_HANDLER_ADDRESS_NO_ERROR_CODE
#undef INTERRUPTION_HANDLER_ADDRESS_ERROR_CODE