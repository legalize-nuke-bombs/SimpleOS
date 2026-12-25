//
// Created by nikita on 18.12.2026.
//

#pragma once

typedef enum {
    file_mode_read,
    file_mode_write,
    file_mode_read_write
} file_mode;


bool file_mode_can_read(file_mode this);
bool file_mode_can_write(file_mode this);

bool file_mode_requires_file_existence(file_mode this);
bool file_mode_requires_file_absence(file_mode this);
