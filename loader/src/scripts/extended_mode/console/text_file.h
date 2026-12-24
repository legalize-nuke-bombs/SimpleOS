//
// Created by nikita on 21.12.2026.
//

#pragma once

#include <shared/types.h>

#define TEXT_FILE_CAPACITY (64 * 1024)

bool text_file_is_plain(const void *data, uint64_t size);
