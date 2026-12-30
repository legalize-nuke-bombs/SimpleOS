#pragma once

#include "modules/user_module.h"
#include <shared/types.h>
#include <kernel/fs/file_mode.h>
#include <kernel/fs/file_error.h>
#include "file/file.h"


extern const struct user_module_vtable disk_module_vtable;
extern struct disk_module disk_module;


file* disk_module_file_open(const char *path, file_mode mode, file_error *error);
