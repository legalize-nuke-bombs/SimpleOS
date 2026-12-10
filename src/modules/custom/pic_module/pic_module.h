//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_PIC_MODULE_H
#define SIMPLEOS_PIC_MODULE_H

#include "../../module.h"
#include "../../../lib/types.h"

extern const struct module_vtable pic_module_vtable;
extern struct pic_module pic_module;

// IRQ numbers identify PIC input lines 0-15, not CPU interrupt vectors.
bool pic_module_set_irq_enabled(uint8_t irq, bool enabled);
// Acknowledge an IRQ after its device has been serviced so the PIC can continue delivery.
void pic_module_send_eoi(uint8_t irq);

bool pit_module_set_frequency(uint32_t frequency);
uint32_t pit_module_get_frequency();

#endif //SIMPLEOS_PIC_MODULE_H
