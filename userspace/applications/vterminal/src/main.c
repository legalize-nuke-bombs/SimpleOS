#include <simple_runtime.h>
#include <stdlib.h>
#include "terminal.h"


int main(const int argc, char **argv) {
    if (argc < 1 || argv[0] == NULL) {
        return 1;
    }

    char *end = NULL;
    const uint64_t tab = strtoull(argv[0], &end, 10);
    if (end == argv[0] || *end != '\0') {
        return 1;
    }
    if (!state.api->display_book_tab(tab)) {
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
