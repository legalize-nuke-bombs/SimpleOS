#pragma once

#include <shared/types.h>


void service_registry_create();
void service_registry_destroy();
bool service_registry_reserve(uint64_t pid, const char *name);
bool service_registry_release(uint64_t pid);
uint64_t service_registry_find(const char *name);
