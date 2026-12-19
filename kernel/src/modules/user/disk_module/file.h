//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_FILE_H
#define SIMPLEOS_FILE_H

struct filesystem;

typedef struct {
    struct filesystem *fs;
} file;

#endif //SIMPLEOS_FILE_H
