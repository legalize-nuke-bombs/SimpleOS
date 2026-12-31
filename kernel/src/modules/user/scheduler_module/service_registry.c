#include "service_registry.h"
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
static service_registry registry;


void service_registry_create() {
    service_names_create(&registry.names);
    service_owners_create(&registry.owners);
}
void service_registry_destroy() {
    service_owners_iterator iterator = service_owners_begin(&registry.owners);
    char **value;
    while (service_owners_next(&registry.owners, &iterator, nullptr, &value)) {
        heap_module_free(*value);
    }
    service_names_destroy(&registry.names);
    service_owners_destroy(&registry.owners);
}


bool service_registry_reserve(const uint64_t pid, const char *name) {
    if (pid == 0 || name == nullptr || name[0] == '\0') {
        return false;
    }
    uint64_t name_size = 0;
    while (name_size < TASK_SERVICE_NAME_SIZE && name[name_size]) {
        name_size++;
    }
    if (name_size == TASK_SERVICE_NAME_SIZE || service_owners_get_ptr(&registry.owners, &pid) != nullptr || service_names_get_ptr(&registry.names, &name) != nullptr) {
        return false;
    }

    char *copy = strdup(name, heap_module_allocate);
    if (copy == nullptr) {
        return false;
    }
    if (!service_owners_try_add(&registry.owners, &pid, copy)) {
        heap_module_free(copy);
        return false;
    }

    const char *key = copy;
    if (!service_names_try_add(&registry.names, &key, pid)) {
        service_owners_remove(&registry.owners, &pid);
        heap_module_free(copy);
        return false;
    }
    return true;
}
bool service_registry_release(const uint64_t pid) {
    if (pid == 0) {
        return false;
    }

    char **owner = service_owners_get_ptr(&registry.owners, &pid);
    if (owner == nullptr) {
        return false;
    }
    char *name = *owner;
    const char *key = name;
    if (!service_names_remove(&registry.names, &key) || !service_owners_remove(&registry.owners, &pid)) {
        return false;
    }
    heap_module_free(name);
    return true;
}
uint64_t service_registry_find(const char *name) {
    if (name == nullptr) {
        return 0;
    }
    const uint64_t *pid = service_names_get_ptr(&registry.names, &name);
    return pid == nullptr ? 0 : *pid;
}
void service_registry_copy_name(const uint64_t pid, char output[TASK_SERVICE_NAME_SIZE]) {
    if (output == nullptr) {
        return;
    }
    output[0] = '\0';

    char **owner = pid ? service_owners_get_ptr(&registry.owners, &pid) : nullptr;
    if (owner == nullptr) {
        return;
    }

    const char *name = *owner;
    for (uint64_t i = 0; i < TASK_SERVICE_NAME_SIZE; i++) {
        output[i] = name[i];
        if (name[i] == '\0') {
            return;
        }
    }
}
