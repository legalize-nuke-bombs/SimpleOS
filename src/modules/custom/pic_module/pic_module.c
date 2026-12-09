//
// Created by nikita on 10.12.2026.
//

#include "pic_module.h"
#include "../../../lib/cpu.h"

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

#define PIT_INPUT_FREQUENCY 1193182U
#define PIT_COMMAND_PORT 0x43
#define PIT_CHANNEL_0_DATA_PORT 0x40

#define PIT_CHANNEL_0 0x00
#define PIT_ACCESS_LOW_HIGH 0x30
#define PIT_MODE_PERIODIC 0x06


static void pic_module_on_create();
static void pic_module_on_destroy();
static void pic_module_on_start();
static void pic_module_on_stop();

const struct module_vtable pic_module_vtable = {
    .name = "pic",
    .on_create = pic_module_on_create,
    .on_destroy = pic_module_on_destroy,
    .on_start = pic_module_on_start,
    .on_stop = pic_module_on_stop
};
struct pic_module {
    struct module base;
    // No masks are cached here: the current value is read from the PIC before each update.
} pic_module;


static void pic_module_on_create() {
    // UEFI still owns the interrupt hardware at this stage, so no ports are touched here.
}
static void pic_module_on_destroy() {

}
static void pic_module_on_start() {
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

    pit_module_set_frequency(1000);

    pic_module_set_irq_enabled(0, true);
    pic_module_set_irq_enabled(1, true);
}
static void pic_module_on_stop() {
    cpu_outb(PIC_MASTER_DATA_PORT, 0xFF);
    cpu_outb(PIC_SLAVE_DATA_PORT, 0xFF);
}


// A mask bit of 1 disables its IRQ; clearing the bit enables the line.
// Only the selected bit is changed; all other lines keep their current state.
bool pic_module_set_irq_enabled(const uint8_t irq, const bool enabled) {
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

void pic_module_send_eoi(const uint8_t irq) {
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

bool pit_module_set_frequency(const uint32_t frequency) {
    if (frequency == 0) {
        return false;
    }

    const uint32_t divisor = (PIT_INPUT_FREQUENCY + frequency / 2) / frequency;
    if (divisor == 0 || divisor > 0xFFFF) {
        return false;
    }

    const uint8_t command = PIT_CHANNEL_0 | PIT_ACCESS_LOW_HIGH | PIT_MODE_PERIODIC;
    cpu_outb(PIT_COMMAND_PORT, command);
    cpu_outb(PIT_CHANNEL_0_DATA_PORT, (uint8_t)divisor);
    cpu_outb(PIT_CHANNEL_0_DATA_PORT, (uint8_t)(divisor >> 8));
    return true;
}