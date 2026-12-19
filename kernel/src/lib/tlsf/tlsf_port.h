#ifndef SIMPLEOS_TLSF_PORT_H
#define SIMPLEOS_TLSF_PORT_H

// mattconte/tlsf v3.2, commit 046e3031054492dde4d9ff4b2e2e4a2bc61afdc4, BSD-3-Clause

#include "../memory.h"
#include <limits.h>
#include <stddef.h>
#include "../../modules/core/panic_module/panic_module.h"

#define printf(...) PANIC("TLSF", __VA_ARGS__)

#ifndef NDEBUG
#define tlsf_assert(condition) do { \
    if (!(condition)) { \
        PANIC("TLSF", "Assertion failed: %s", #condition); \
    } \
} while (0)
#else
#define tlsf_assert(condition) ((void)0)
#endif

#endif // SIMPLEOS_TLSF_PORT_H
