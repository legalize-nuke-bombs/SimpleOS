//
// Created by nikita on 10.12.2026.
//

#include "pic_module.h"
#include <shared/cpu.h>
#include <shared/math.h>
#include "modules/core/interruption_handler_module/interruption_handler_module.h"
#include <shared/saction.h>
#include "modules/core/logger_module/logger_module.h"
#include "modules/user/config_module/config_module.h"

// Legacy dual-8259 controllers use the separate x86 I/O-port address space.
// Command ports accept controller commands; data ports carry initialization bytes and IRQ masks.
#define PIC_MASTER_COMMAND_PORT 0x20
#define PIC_MASTER_DATA_PORT 0x21
#define PIC_SLAVE_COMMAND_PORT 0xA0
#define PIC_SLAVE_DATA_PORT 0xA1

// ICW means Initialization Command Word.
// ICW1 starts initialization in cascade mode and requires ICW4 to follow.
#define PIC_ICW1_INIT 0x11
// ICW4 selects the 8086/88 operating mode.
#define PIC_ICW4_8086 0x01
// Non-specific End Of Interrupt: acknowledge the IRQ currently being serviced.
#define PIC_EOI 0x20

// ICW2 vector bases: master IRQ 0-7 become vectors 32-39, slave IRQ 8-15 become 40-47.
#define PIC_MASTER_VECTOR_OFFSET 0x20
#define PIC_SLAVE_VECTOR_OFFSET 0x28




#define PIC_KEYBOARD_PORT 0x60




#define PIT_INPUT_FREQUENCY 1193182U
#define PIT_FREQUENCY_DEFAULT 100
#define PIT_FREQUENCY_MIN 19
#define PIT_FREQUENCY_MAX 10000
#define PIT_COMMAND_PORT 0x43
#define PIT_CHANNEL_0_DATA_PORT 0x40

#define PIT_CHANNEL_0 0x00
#define PIT_ACCESS_LOW_HIGH 0x30
#define PIT_MODE_PERIODIC 0x06


static void pic_module_on_create();
static void pic_module_on_destroy();

const struct user_module_vtable pic_module_vtable = {
    .base.name = "pic",
    .base.on_create = pic_module_on_create,
    .base.on_destroy = pic_module_on_destroy,
    MODULE_DEPS(&config_module)
};
struct pic_module {
    struct user_module base;

    bool keyboard_e0_active_prefix;
    uint64_t pit_tick_nanoseconds;

    struct saction on_timer;
    struct saction on_keyboard_input;
} pic_module;




static bool pic_module_set_irq_enabled(uint8_t irq, bool enabled); // IRQ numbers identify PIC input lines 0-15, not CPU interrupt vectors.
static void pic_module_send_eoi(uint8_t irq); // Acknowledge an IRQ after its device has been serviced so the PIC can continue delivery.
static bool pic_module_set_pit_frequency(uint64_t frequency);

static void pic_module_setup_callbacks();
static void pic_module_drop_callbacks();


static void pic_module_on_create() {
    saction_create(&pic_module.on_timer);
    saction_create(&pic_module.on_keyboard_input);

    // Start the ICW sequence on both controllers. The next three writes provide ICW2, ICW3 and ICW4.
    cpu_outb(PIC_MASTER_COMMAND_PORT, PIC_ICW1_INIT);
    cpu_outb(PIC_SLAVE_COMMAND_PORT, PIC_ICW1_INIT);

    // ICW2: keep hardware IRQ vectors away from the CPU exception vectors 0-31.
    cpu_outb(PIC_MASTER_DATA_PORT, PIC_MASTER_VECTOR_OFFSET);
    cpu_outb(PIC_SLAVE_DATA_PORT, PIC_SLAVE_VECTOR_OFFSET);

    // ICW3: the slave is connected to master IRQ 2.
    // The master uses a bit mask (1 << 2), while the slave uses its numeric cascade identity.
    cpu_outb(PIC_MASTER_DATA_PORT, 4);
    cpu_outb(PIC_SLAVE_DATA_PORT, 2);

    // ICW4: both controllers are attached to an x86 processor.
    cpu_outb(PIC_MASTER_DATA_PORT, PIC_ICW4_8086);
    cpu_outb(PIC_SLAVE_DATA_PORT, PIC_ICW4_8086);

    // Mask bits are active-high: 1 blocks an IRQ, 0 allows it. Start with every line blocked.
    cpu_outb(PIC_MASTER_DATA_PORT, 0xFF);
    cpu_outb(PIC_SLAVE_DATA_PORT, 0xFF);

    uint64_t pit_frequency;
    const setting_status status = config_module_get_u64("pit_frequency", PIT_FREQUENCY_DEFAULT, &pit_frequency);
    if (status != setting_status_ok || pit_frequency < PIT_FREQUENCY_MIN || pit_frequency > PIT_FREQUENCY_MAX) {
        pit_frequency = PIT_FREQUENCY_DEFAULT;
        LOG(WARN, "PIC module invalid pit_frequency, fallback to %llu", pit_frequency);
    }
    if (!pic_module_set_pit_frequency(pit_frequency)) {
        pit_frequency = PIT_FREQUENCY_DEFAULT;
        pic_module_set_pit_frequency(pit_frequency);
    }
    LOG(INFO, "PIC module pit_frequency=%llu", pit_frequency);

    pic_module_setup_callbacks();

    pic_module_set_irq_enabled(0, true);
    pic_module_set_irq_enabled(1, true);
}
static void pic_module_on_destroy() {
    cpu_outb(PIC_MASTER_DATA_PORT, 0xFF);
    cpu_outb(PIC_SLAVE_DATA_PORT, 0xFF);

    pic_module_drop_callbacks();

    saction_destroy(&pic_module.on_keyboard_input);
    saction_destroy(&pic_module.on_timer);
}





// IRQ numbers identify PIC input lines 0-15, not CPU interrupt vectors.
static bool pic_module_set_irq_enabled(const uint8_t irq, const bool enabled) {
    if (irq >= 16) {
        return false;
    }
    const uint16_t port = irq < 8 ? PIC_MASTER_DATA_PORT : PIC_SLAVE_DATA_PORT;
    const uint8_t irq_mask = (uint8_t)(1U << (irq % 8));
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
    if (irq >= 16) {
        return;
    }
    // A slave IRQ travels through the cascade, so both controllers must be acknowledged.
    // A master IRQ requires an EOI only on the master.
    if (irq >= 8) {
        cpu_outb(PIC_SLAVE_COMMAND_PORT, PIC_EOI);
    }
    cpu_outb(PIC_MASTER_COMMAND_PORT, PIC_EOI);
}

static bool pic_module_set_pit_frequency(const uint64_t frequency) {
    if (frequency == 0) {
        return false;
    }

    const uint64_t divisor = (PIT_INPUT_FREQUENCY + frequency / 2) / frequency;
    if (divisor == 0 || divisor > 0xFFFF) {
        return false;
    }

    pic_module.pit_tick_nanoseconds = (uint64_t)MATH_1B * divisor / PIT_INPUT_FREQUENCY;

    const uint8_t command = PIT_CHANNEL_0 | PIT_ACCESS_LOW_HIGH | PIT_MODE_PERIODIC;
    cpu_outb(PIT_COMMAND_PORT, command);
    cpu_outb(PIT_CHANNEL_0_DATA_PORT, (uint8_t)divisor);
    cpu_outb(PIT_CHANNEL_0_DATA_PORT, (uint8_t)(divisor >> 8));
    return true;
}




static void pic_module_handle_irq_0(const struct interruption_handler_args *args);
static void pic_module_handle_irq_1(const struct interruption_handler_args *args);
static void pic_module_handle_irq_7(const struct interruption_handler_args *args);
static void pic_module_setup_callbacks() {
    interruption_handler_module_set_custom_handler(interruption_code_irq_0, pic_module_handle_irq_0);
    interruption_handler_module_set_custom_handler(interruption_code_irq_1, pic_module_handle_irq_1);
    interruption_handler_module_set_custom_handler(interruption_code_irq_7, pic_module_handle_irq_7);
}
static void pic_module_drop_callbacks() {
    interruption_handler_module_drop_custom_handler(interruption_code_irq_7, pic_module_handle_irq_7);
    interruption_handler_module_drop_custom_handler(interruption_code_irq_1, pic_module_handle_irq_1);
    interruption_handler_module_drop_custom_handler(interruption_code_irq_0, pic_module_handle_irq_0);
}



static void pic_module_handle_irq_0(const struct interruption_handler_args *args) {
    pic_module_send_eoi(0);
    struct pic_timer_callback_args context = {
        .nanoseconds = pic_module.pit_tick_nanoseconds,
        .interrupted_frame = args->interrupted_frame,
        .next_frame = args->next_frame,
        .next_frame_is_initial = args->next_frame_is_initial,
    };
    saction_invoke(&pic_module.on_timer, &context);
}
static void pic_module_handle_irq_1(const struct interruption_handler_args *args) {
    uint8_t code = cpu_inb(PIC_KEYBOARD_PORT); // Reading must go before sending eoi
    pic_module_send_eoi(1);

    if (code == 0xE0) {
        pic_module.keyboard_e0_active_prefix = true;
        return;
    }

    if (code > 0xE0) {
        pic_module.keyboard_e0_active_prefix = false;
        return;
    }

    const bool down = (code < 128);
    code = down ? code : (code - 128);

    if (pic_module.keyboard_e0_active_prefix) {
        code |= 0x80;
        pic_module.keyboard_e0_active_prefix = false;
    }

    struct pic_keyboard_input_callback_args context = {
        .code = code,
        .down = down
    };
    saction_invoke(&pic_module.on_keyboard_input, &context);
}
static void pic_module_handle_irq_7(const struct interruption_handler_args *args) {
    // Removing this handler will cause panic on first irq7
}



bool pic_module_timer_subscribe(void *listener, void (*f)(void *listener, void *context)) {
    return saction_try_subscribe(&pic_module.on_timer, listener, f);
}
bool pic_module_timer_unsubscribe(void *listener) {
    return saction_unsubscribe(&pic_module.on_timer, listener);
}

bool pic_module_keyboard_input_subscribe(void *listener, void (*f)(void *listener, void *context)) {
    return saction_try_subscribe(&pic_module.on_keyboard_input, listener, f);
}
bool pic_module_keyboard_input_unsubscribe(void *listener) {
    return saction_unsubscribe(&pic_module.on_keyboard_input, listener);
}