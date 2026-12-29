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

typedef struct {
    bool append;
    bool has_max_size;
    uint64_t max_size;
    bool rewrite_on_overflow;
    bool clear_on_overflow;
    bool has_record_size;
    uint64_t record_size;
} file_handle_options;

typedef struct {
    file_access access;
    file_existence existence;
    file_content initial_content;
    file_handle_options handle;
} file_mode;

bool file_mode_valid(file_mode mode);
