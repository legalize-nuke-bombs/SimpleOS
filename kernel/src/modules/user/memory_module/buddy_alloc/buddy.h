#ifndef SIMPLEOS_BUDDY_H
#define SIMPLEOS_BUDDY_H

// spaskalev/buddy_alloc v1.3.2, 0BSD

#include <shared/types.h>
#include <stddef.h>
#include <limits.h>
#include <shared/memory.h>

typedef __UINTPTR_TYPE__ uintptr_t;
typedef __INT64_TYPE__ ssize_t;

#ifndef SIZE_MAX
#define SIZE_MAX __SIZE_MAX__
#endif

#define BUDDY_HEADER
#define BUDDY_PRINTF(...) ((void)0)

#include "buddy_alloc.h"

#endif //SIMPLEOS_BUDDY_H
