#ifndef SIMPLEOS_SHARED_INI_H
#define SIMPLEOS_SHARED_INI_H

#include "types.h"

typedef int32_t (*ini_handler_t)(void* user, const char* section, const char* key, const char* value);

int32_t ini_parse_string(char* buffer, ini_handler_t handler, void* user);

#endif
