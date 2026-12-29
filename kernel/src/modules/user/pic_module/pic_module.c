//
// Created by nikita on 10.12.2026.
//

#include "pic_module.h"
#include <shared/cpu.h>
#include <shared/limits.h>
#include <shared/saction.h>
#include "modules/core/interruption_handler_module/interruption_handler_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "modules/user/config_module/config_module.h"
#include "pit.h"
#include "ps2_keyboard_decoder.h"


#define PIC_MASTER_COMMAND_PORT 0x20
#define PIC_MASTER_DATA_PORT 0x21
#define PIC_SLAVE_COMMAND_PORT 0xA0
#define PIC_SLAVE_DATA_PORT 0xA1
#define PIC_ICW1_INIT 0x11
#define PIC_ICW4_8086 0x01
#define PIC_EOI 0x20
#define PIC_MASTER_VECTOR_OFFSET 0x20
#define PIC_SLAVE_VECTOR_OFFSET 0x28
#define PIC_IRQ_LINES_NUM 16
#define PIC_IRQS_PER_CONTROLLER 8
#define PIC_IRQ_PIT 0
#define PIC_IRQ_KEYBOARD 1
#define PIC_IRQ_CASCADE 2
#define PIC_IRQ_SPURIOUS_MASTER 7
#define PIC_MASTER_IRQ_VECTOR(irq) ((enum interruption_code)(PIC_MASTER_VECTOR_OFFSET + (irq)))

#define I8042_STATUS_PORT 0x64
#define I8042_STATUS_OUTPUT_BUFFER_FULL 0x01
#define I8042_STATUS_AUX_OUTPUT_BUFFER_FULL 0x20
#define PS2_KEYBOARD_DATA_PORT 0x60


static void pic_module_on_create();
static void pic_module_on_destroy();
static bool pic_module_set_irq_enabled(uint8_t irq, bool enabled);
static void pic_module_send_eoi(uint8_t irq);
static void pic_module_setup_callbacks();
static void pic_module_drop_callbacks();
static void pic_module_handle_irq_0(const struct interruption_handler_args *args);
static void pic_module_handle_irq_1(const struct interruption_handler_args *args);
static void pic_module_handle_spurious_irq_7(const struct interruption_handler_args *args);


const struct user_module_vtable pic_module_vtable = {
    .base.name = "pic",
    .base.on_create = pic_module_on_create,
    .base.on_destroy = pic_module_on_destroy,
    MODULE_DEPS(&config_module)
};
struct pic_module {
    struct user_module base;
    pit pit;
    ps2_keyboard_decoder keyboard_decoder;
    struct saction on_timer;
    struct saction on_keyboard_input;
} pic_module;


static void pic_module_on_create() {
    pit_create(&pic_module.pit);
    ps2_keyboard_decoder_create(&pic_module.keyboard_decoder);
    saction_create(&pic_module.on_timer);
    saction_create(&pic_module.on_keyboard_input);

    cpu_outb(PIC_MASTER_COMMAND_PORT, PIC_ICW1_INIT);
    cpu_outb(PIC_SLAVE_COMMAND_PORT, PIC_ICW1_INIT);
    cpu_outb(PIC_MASTER_DATA_PORT, PIC_MASTER_VECTOR_OFFSET);
    cpu_outb(PIC_SLAVE_DATA_PORT, PIC_SLAVE_VECTOR_OFFSET);

    // The master uses a cascade bitmask, while the slave uses its numeric cascade identity.
    cpu_outb(PIC_MASTER_DATA_PORT, 1U << PIC_IRQ_CASCADE);
    cpu_outb(PIC_SLAVE_DATA_PORT, PIC_IRQ_CASCADE);
    cpu_outb(PIC_MASTER_DATA_PORT, PIC_ICW4_8086);
    cpu_outb(PIC_SLAVE_DATA_PORT, PIC_ICW4_8086);
    cpu_outb(PIC_MASTER_DATA_PORT, UINT8_MAX);
    cpu_outb(PIC_SLAVE_DATA_PORT, UINT8_MAX);

    uint64_t frequency;
    const setting_status status = config_module_get_u64("pit_frequency", PIT_FREQUENCY_DEFAULT, &frequency);
    bool frequency_set = false;
    if (status == setting_status_ok) {
        frequency_set = pit_set_frequency(&pic_module.pit, frequency);
    }
    if (!frequency_set) {
        const uint64_t requested_frequency = frequency;
        frequency = PIT_FREQUENCY_DEFAULT;
        if (status == setting_status_ok) {
            LOG(WARN, "PIC module invalid pit_frequency=%llu, fallback to %llu",
                (unsigned long long)requested_frequency, (unsigned long long)frequency);
        }
        else {
            LOG(WARN, "PIC module failed to get pit_frequency, fallback to %llu", (unsigned long long)frequency);
        }
        if (!pit_set_frequency(&pic_module.pit, frequency)) {
            PANIC(pic_module_vtable.base.name, "Failed to set default PIT frequency");
        }
    }
    LOG(INFO, "PIC module pit_frequency=%llu", (unsigned long long)frequency);

    pic_module_setup_callbacks();
    if (!pic_module_set_irq_enabled(PIC_IRQ_PIT, true) || !pic_module_set_irq_enabled(PIC_IRQ_KEYBOARD, true)) {
        PANIC(pic_module_vtable.base.name, "Failed to enable PIT or keyboard IRQ");
    }
}
static void pic_module_on_destroy() {
    cpu_outb(PIC_MASTER_DATA_PORT, UINT8_MAX);
    cpu_outb(PIC_SLAVE_DATA_PORT, UINT8_MAX);

    pic_module_drop_callbacks();
    saction_destroy(&pic_module.on_keyboard_input);
    saction_destroy(&pic_module.on_timer);
    ps2_keyboard_decoder_destroy(&pic_module.keyboard_decoder);
    pit_destroy(&pic_module.pit);
}


bool pic_module_timer_subscribe(void *listener, void (*handler)(void *listener, void *context)) {
    return saction_try_subscribe(&pic_module.on_timer, listener, handler);
}
bool pic_module_timer_unsubscribe(void *listener) {
    return saction_unsubscribe(&pic_module.on_timer, listener);
}

bool pic_module_keyboard_input_subscribe(void *listener, void (*handler)(void *listener, void *context)) {
    return saction_try_subscribe(&pic_module.on_keyboard_input, listener, handler);
}
bool pic_module_keyboard_input_unsubscribe(void *listener) {
    return saction_unsubscribe(&pic_module.on_keyboard_input, listener);
}


static bool pic_module_set_irq_enabled(const uint8_t irq, const bool enabled) {
    if (irq >= PIC_IRQ_LINES_NUM) {
        return false;
    }
    if (enabled && irq >= PIC_IRQS_PER_CONTROLLER) {
        uint8_t master_mask = cpu_inb(PIC_MASTER_DATA_PORT);
        master_mask &= (uint8_t)~(1U << PIC_IRQ_CASCADE);
        cpu_outb(PIC_MASTER_DATA_PORT, master_mask);
    }

    const uint16_t port = irq < PIC_IRQS_PER_CONTROLLER ? PIC_MASTER_DATA_PORT : PIC_SLAVE_DATA_PORT;
    const uint8_t irq_mask = (uint8_t)(1U << (irq % PIC_IRQS_PER_CONTROLLER));
    uint8_t mask = cpu_inb(port);
    if (enabled) {
        mask &= (uint8_t)~irq_mask;
    }
    else {
        mask |= irq_mask;
    }
    cpu_outb(port, mask);
    return true;
}
static void pic_module_send_eoi(const uint8_t irq) {
    if (irq >= PIC_IRQ_LINES_NUM) {
        return;
    }
    if (irq >= PIC_IRQS_PER_CONTROLLER) {
        cpu_outb(PIC_SLAVE_COMMAND_PORT, PIC_EOI);
    }
    cpu_outb(PIC_MASTER_COMMAND_PORT, PIC_EOI);
}


static void pic_module_setup_callbacks() {
    if (!interruption_handler_module_set_custom_handler(PIC_MASTER_IRQ_VECTOR(PIC_IRQ_PIT), pic_module_handle_irq_0) ||
        !interruption_handler_module_set_custom_handler(PIC_MASTER_IRQ_VECTOR(PIC_IRQ_KEYBOARD), pic_module_handle_irq_1) ||
        !interruption_handler_module_set_custom_handler(PIC_MASTER_IRQ_VECTOR(PIC_IRQ_SPURIOUS_MASTER), pic_module_handle_spurious_irq_7)) {
        PANIC(pic_module_vtable.base.name, "Failed to register IRQ handlers");
    }
}
static void pic_module_drop_callbacks() {
    interruption_handler_module_drop_custom_handler(PIC_MASTER_IRQ_VECTOR(PIC_IRQ_SPURIOUS_MASTER), pic_module_handle_spurious_irq_7);
    interruption_handler_module_drop_custom_handler(PIC_MASTER_IRQ_VECTOR(PIC_IRQ_KEYBOARD), pic_module_handle_irq_1);
    interruption_handler_module_drop_custom_handler(PIC_MASTER_IRQ_VECTOR(PIC_IRQ_PIT), pic_module_handle_irq_0);
}


static void pic_module_handle_irq_0(const struct interruption_handler_args *args) {
    pic_module_send_eoi(PIC_IRQ_PIT);
    struct pic_timer_callback_args context = {
        .period_ns = pic_module.pit.period_ns,
        .interrupted_frame = args->interrupted_frame,
        .next_frame = args->next_frame,
        .next_frame_is_initial = args->next_frame_is_initial,
    };
    saction_invoke(&pic_module.on_timer, &context);
}
static void pic_module_handle_irq_1(const struct interruption_handler_args *args) {
    const uint8_t status = cpu_inb(I8042_STATUS_PORT);
    if ((status & I8042_STATUS_OUTPUT_BUFFER_FULL) == 0) {
        pic_module_send_eoi(PIC_IRQ_KEYBOARD);
        return;
    }

    const uint8_t raw_code = cpu_inb(PS2_KEYBOARD_DATA_PORT);
    pic_module_send_eoi(PIC_IRQ_KEYBOARD);
    if (status & I8042_STATUS_AUX_OUTPUT_BUFFER_FULL) {
        return;
    }

    ps2_keyboard_event event;
    if (!ps2_keyboard_decoder_decode(&pic_module.keyboard_decoder, raw_code, &event)) {
        return;
    }
    struct pic_keyboard_input_callback_args context = {
        .code = event.code,
        .down = event.down,
    };
    saction_invoke(&pic_module.on_keyboard_input, &context);
}
static void pic_module_handle_spurious_irq_7(const struct interruption_handler_args *args) {
    // With IRQ7 masked, ISR7 is clear on this path. A spurious IRQ7 must not receive EOI.
}
