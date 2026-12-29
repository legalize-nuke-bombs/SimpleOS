#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-variable"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <shared/memory.h>

typedef __INT64_TYPE__ ssize_t;

#define BUDDY_HEADER
#define BUDDY_PRINTF(...) ((void)0)
#define BUDDY_ALLOC_IMPLEMENTATION
#include "buddy_alloc.h"

#pragma clang diagnostic pop
