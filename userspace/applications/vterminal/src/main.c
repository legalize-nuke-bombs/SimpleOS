#include <simple_runtime.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include "terminal.h"


static bool parse_tab(const char *text, uint64_t *output);


int main(const int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <tab>\n", argv[0]);
        return 1;
    }

    uint64_t tab;
    if (!parse_tab(argv[1], &tab)) {
        fprintf(stderr, "invalid tab: %s\n", argv[1]);
        return 1;
    }
    if (!state.api->display_book_tab(tab)) {
        fprintf(stderr, "failed to book display tab %" PRIu64 "\n", tab);
        return 1;
    }

    terminal *term = terminal_create(tab);
    if (term == NULL) {
        state.api->display_release_tab(tab);
        return 1;
    }

    const bool result = terminal_run(term);
    terminal_destroy(term);
    state.api->display_release_tab(tab);
    return result ? 0 : 1;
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
