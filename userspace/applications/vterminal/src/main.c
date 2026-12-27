#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include "terminal.h"


int main(const int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <tab>\n", argv[0]);
        return 1;
    }

    char *end = NULL;
    const uint64_t tab = strtoull(argv[1], &end, 10);
    if (end == argv[1] || *end != '\0') {
        fprintf(stderr, "invalid tab: %s\n", argv[1]);
        return 1;
    }
    if (!state.api->display_book_tab(tab)) {
        fprintf(stderr, "failed to book display tab %llu\n", (unsigned long long)tab);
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
