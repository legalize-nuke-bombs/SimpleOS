//
// Created by nikita on 18.12.2026.
//

#pragma once

#include <shared/types.h>

typedef uint64_t file_mode;

#define FILE_MODE_READ  ((file_mode)1 << 0)
#define FILE_MODE_WRITE ((file_mode)1 << 1)
