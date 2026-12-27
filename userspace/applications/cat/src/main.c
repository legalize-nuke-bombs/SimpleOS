#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>


static bool print_file(const char *path);


int main(const int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "usage: cat <path> [path ...]\n");
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        if (!print_file(argv[i])) {
            return 1;
        }
    }
    return 0;
}


static bool print_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        fprintf(stderr, "cat: failed to open %s\n", path);
        return false;
    }

    char buffer[4096];
    bool result = true;
    while (true) {
        const uint64_t size = fread(buffer, 1, sizeof(buffer), file);
        if (size > 0 && fwrite(buffer, 1, size, stdout) != size) {
            fprintf(stderr, "cat: failed to write output\n");
            result = false;
            break;
        }
        if (size < sizeof(buffer)) {
            if (ferror(file)) {
                fprintf(stderr, "cat: failed to read %s\n", path);
                result = false;
            }
            break;
        }
    }

    fclose(file);
    return result;
}
