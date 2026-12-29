#pragma once

#include <shared/types.h>
#include <shared/tdict.h>
#include <shared/hash.h>
#include "modules/user/heap_module/heap_module.h"

typedef struct child_record {
    int64_t exit_code;
    bool finished;
} child_record;

static uint64_t child_records_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool child_records_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
TDICT_DEFINE(child_records, uint64_t, child_record, child_records_hash_fn, child_records_equals_fn, heap_module_allocate, heap_module_free);
