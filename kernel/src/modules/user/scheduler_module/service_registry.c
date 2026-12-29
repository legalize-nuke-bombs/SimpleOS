#include "service_registry.h"


void service_registry_create(service_registry *this) {
    service_names_create(&this->names);
    service_owners_create(&this->owners);
}
void service_registry_destroy(service_registry *this) {
    service_owners_iterator iterator = service_owners_begin(&this->owners);
    char **value;
    while (service_owners_next(&this->owners, &iterator, NULL, &value)) {
        heap_module_free(*value);
    }
    service_names_destroy(&this->names);
    service_owners_destroy(&this->owners);
}


bool service_registry_reserve(service_registry *this, const uint64_t pid, const char *name) {
    if (this == NULL || pid == 0 || name == NULL || name[0] == '\0' || service_owners_get_ptr(&this->owners, &pid) != NULL || service_names_get_ptr(&this->names, &name) != NULL) {
        return false;
    }

    char *copy = strdup(name, heap_module_allocate);
    if (copy == NULL) {
        return false;
    }
    if (!service_owners_try_add(&this->owners, &pid, copy)) {
        heap_module_free(copy);
        return false;
    }

    const char *key = copy;
    if (!service_names_try_add(&this->names, &key, pid)) {
        service_owners_remove(&this->owners, &pid);
        heap_module_free(copy);
        return false;
    }
    return true;
}
bool service_registry_release(service_registry *this, const uint64_t pid) {
    if (this == NULL || pid == 0) {
        return false;
    }

    char **owner = service_owners_get_ptr(&this->owners, &pid);
    if (owner == NULL) {
        return false;
    }
    char *name = *owner;
    const char *key = name;
    if (!service_names_remove(&this->names, &key) || !service_owners_remove(&this->owners, &pid)) {
        return false;
    }
    heap_module_free(name);
    return true;
}
uint64_t service_registry_find(const service_registry *this, const char *name) {
    if (this == NULL || name == NULL) {
        return 0;
    }
    const uint64_t *pid = service_names_get_ptr(&this->names, &name);
    return pid == NULL ? 0 : *pid;
}
