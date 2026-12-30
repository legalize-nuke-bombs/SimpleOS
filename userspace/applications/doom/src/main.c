#include <errno.h>
#include <kernel/display/display_tabs.h>
#include <stdio.h>
#include <stdlib.h>
#include "application/application.h"


static bool parse_tab(const char *text, uint64_t *output);


int main(const int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <wad_filename> <tab>\n", argv[0]);
        return 1;
    }

    uint64_t tab;
    if (!parse_tab(argv[2], &tab)) {
        fprintf(stderr, "invalid tab: %s\n", argv[2]);
        return 1;
    }

    application application;
    if (!application_create(&application, argv[0], argv[1], tab)) {
        fprintf(stderr, "SimpleOS Doom initialization failed: %s\n", SDL_GetError());
        application_destroy(&application);
        return 1;
    }
    application_run(&application);
    application_destroy(&application);
    return 0;
}


static bool parse_tab(const char *text, uint64_t *output) {
    if (text == NULL || *text == '\0') {
        return false;
    }
    for (const char *cursor = text; *cursor; cursor++) {
        if (*cursor < '0' || *cursor > '9') {
            return false;
        }
    }

    errno = 0;
    char *end = NULL;
    const uint64_t tab = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || tab >= DISPLAY_MODULE_TABS_NUM || tab == DISPLAY_MODULE_KERNEL_TAB) {
        return false;
    }
    *output = tab;
    return true;
}
