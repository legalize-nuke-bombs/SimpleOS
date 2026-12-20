//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_CMD_H
#define SIMPLEOS_CMD_H

typedef struct {
    const char *name;
    const char *description;
    void (*execute)(const char *args);
} cmd;

#endif //SIMPLEOS_CMD_H
