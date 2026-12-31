#pragma once

#include "file/file.h"
#include <kernel/fs/file_error.h>


file* shmfs_create(uint64_t size, file_error *error);
file* shmfs_open(file *source, file_access access, file_error *error);
