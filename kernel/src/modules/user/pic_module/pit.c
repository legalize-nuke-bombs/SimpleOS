#include "pit.h"
#include <shared/cpu.h>
#include <shared/limits.h>


#define PIT_INPUT_HZ 1193182U
#define PIT_FREQUENCY_MIN 19
#define PIT_FREQUENCY_MAX 10000
#define PIT_COMMAND_PORT 0x43
#define PIT_CHANNEL_0_DATA_PORT 0x40
#define PIT_CHANNEL_0 0x00
#define PIT_ACCESS_LOW_HIGH 0x30
#define PIT_MODE_SQUARE_WAVE 0x06
#define PIT_NANOSECONDS_PER_SECOND 1000000000ULL


void pit_create(pit *this) {
    if (this == NULL) {
        return;
    }
    *this = (pit){0};
}
void pit_destroy(pit *this) {
    if (this == NULL) {
        return;
    }
    *this = (pit){0};
}


bool pit_set_frequency(pit *this, const uint64_t frequency) {
    if (this == NULL || frequency < PIT_FREQUENCY_MIN || frequency > PIT_FREQUENCY_MAX) {
        return false;
    }

    const uint64_t divisor = (PIT_INPUT_HZ + frequency / 2) / frequency;
    if (divisor == 0 || divisor > UINT16_MAX) {
        return false;
    }

    const uint8_t command = PIT_CHANNEL_0 | PIT_ACCESS_LOW_HIGH | PIT_MODE_SQUARE_WAVE;
    cpu_outb(PIT_COMMAND_PORT, command);
    cpu_outb(PIT_CHANNEL_0_DATA_PORT, (uint8_t)divisor);
    cpu_outb(PIT_CHANNEL_0_DATA_PORT, (uint8_t)(divisor >> 8));
    this->period_ns = (PIT_NANOSECONDS_PER_SECOND * divisor + PIT_INPUT_HZ / 2) / PIT_INPUT_HZ;
    return true;
}
