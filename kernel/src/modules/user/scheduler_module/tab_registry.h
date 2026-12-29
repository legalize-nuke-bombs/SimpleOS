#pragma once

#include <shared/types.h>


void tab_registry_create();
void tab_registry_destroy();
bool tab_registry_book(uint64_t pid, uint64_t tab);
bool tab_registry_release(uint64_t pid, uint64_t tab);
bool tab_registry_owns(uint64_t pid, uint64_t tab);
uint64_t tab_registry_get_owner(uint64_t tab);
void tab_registry_release_all(uint64_t pid);
