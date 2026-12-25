//
// Created by nikita on 19.12.2026.
//

#include "file_mode.h"


bool file_mode_can_read(const file_mode this) {
    return this == file_mode_read || this == file_mode_read_write;
}
bool file_mode_can_write(const file_mode this) {
    return this == file_mode_write || this == file_mode_read_write;
}

bool file_mode_requires_file_existence(const file_mode this) {
    return this == file_mode_read;
}
bool file_mode_requires_file_absence(const file_mode this) {
    return false;
}