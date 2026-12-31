#include <stdio.h>
#include "application/application.h"


int main(const int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <wad_filename>\n", argv[0]);
        return 1;
    }

    application application;
    if (!application_create(&application, argv[0], argv[1])) {
        fprintf(stderr, "SimpleOS Doom initialization failed: %s\n", SDL_GetError());
        application_destroy(&application);
        return 1;
    }
    application_run(&application);
    application_destroy(&application);
    return 0;
}
