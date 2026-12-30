#pragma once

#include <shared/types.h>

typedef enum {
    file_access_read_only,
    file_access_write_only,
    file_access_read_write
} file_access;

typedef enum {
    file_must_exist,
    file_may_be_created,
    file_must_be_new
} file_existence;

typedef enum {
    file_content_preserve,
    file_content_clear
} file_content;

typedef struct file_mode {
    file_access access;
    file_existence existence;
    file_content initial_content;
    bool append;
} file_mode;

bool file_mode_valid(file_mode mode);
