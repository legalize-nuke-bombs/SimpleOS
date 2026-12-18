//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_FILE_MODE_H
#define SIMPLEOS_FILE_MODE_H

typedef enum {
    file_mode_read,
    file_mode_write
} file_mode;


bool file_mode_can_read(file_mode this);
bool file_mode_can_write(file_mode this);

bool file_mode_requires_file_existence(file_mode this);
bool file_mode_requires_file_absence(file_mode this);

#endif //SIMPLEOS_FILE_MODE_H
