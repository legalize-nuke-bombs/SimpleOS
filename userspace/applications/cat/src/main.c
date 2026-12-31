#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>


static bool print_file(const char *path);


int main(const int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "usage: cat <path> [path ...]\n");
        return 1;
    }

    bool result = true;
    for (int i = 1; i < argc; i++) {
        if (!print_file(argv[i])) {
            result = false;
        }
    }
    if (fflush(stdout) != 0) {
        result = false;
    }
    return result ? 0 : 1;
}


static bool print_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (file == nullptr) {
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

    if (fclose(file) != 0) {
        result = false;
    }
    return result;
}
