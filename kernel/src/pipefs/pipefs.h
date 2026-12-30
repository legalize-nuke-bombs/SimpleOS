#pragma once

#include "file/file.h"
#include <kernel/fs/file_error.h>


file* pipefs_create(uint64_t capacity, uint64_t record_size, file_error *error);
file* pipefs_open(file *source, file_access access, file_error *error);
