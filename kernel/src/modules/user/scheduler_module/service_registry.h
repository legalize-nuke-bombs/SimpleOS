#pragma once

#include <shared/types.h>
#include <shared/tdict.h>
#include <shared/hash.h>
#include <shared/string.h>
#include "modules/user/heap_module/heap_module.h"


static uint64_t service_names_hash_fn(const char *const *key) {
    return hash_string(*key);
}
static bool service_names_equals_fn(const char *const *a, const char *const *b) {
    return strcmp(*a, *b) == 0;
}
static uint64_t service_owners_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool service_owners_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
typedef const char *service_name;
TDICT_DEFINE(service_names, service_name, uint64_t, service_names_hash_fn, service_names_equals_fn, heap_module_allocate, heap_module_free);
TDICT_DEFINE(service_owners, uint64_t, char*, service_owners_hash_fn, service_owners_equals_fn, heap_module_allocate, heap_module_free);


typedef struct service_registry {
    service_names names;
    service_owners owners;
} service_registry;


void service_registry_create(service_registry *this);
void service_registry_destroy(service_registry *this);
bool service_registry_reserve(service_registry *this, uint64_t pid, const char *name);
bool service_registry_release(service_registry *this, uint64_t pid);
uint64_t service_registry_find(const service_registry *this, const char *name);
