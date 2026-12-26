//
// Created by nikita on 22.12.2026.
//

#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>

static bool read_file(const char* path, char** out_data, uint64_t* out_size) {
    if (!path || !out_data) {
        return false;
    }

    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }

    const int64_t size = ftell(f);
    if (size < 0) {
        fclose(f);
        return false;
    }
    rewind(f);

    char* buffer = malloc((uint64_t)size + 1);
    if (!buffer) {
        fclose(f);
        return false;
    }

    const uint64_t read_bytes = fread(buffer, 1, (uint64_t)size, f);
    fclose(f);

    if (read_bytes != (uint64_t)size) {
        free(buffer);
        return false;
    }

    buffer[size] = 0;
    *out_data = buffer;
    if (out_size) {
        *out_size = (uint64_t)size;
    }
    return true;
}


int main() {
    char* window_manager;
    uint64_t window_manager_size;
    if (!read_file("A:/window_manager.elf", &window_manager, &window_manager_size)) {
        return 1;
    }

    char* vterminal;
    uint64_t vterminal_size;
    if (!read_file("A:/vterminal.elf", &vterminal, &vterminal_size)) {
        free(window_manager);
        return 1;
    }

    char arg[32];
    char* args[1];
    args[0] = arg;

    snprintf(args[0], sizeof(arg), "%llu", (unsigned long long)DISPLAY_MODULE_USER_PRIMARY_TAB);
    state.api->execute("window_manager", window_manager, window_manager_size, false, FD_INVALID, FD_INVALID, 1, args);

    for (uint64_t i = 0; i < DISPLAY_MODULE_TABS_NUM; i++) {
        if (i == DISPLAY_MODULE_USER_PRIMARY_TAB || i == DISPLAY_MODULE_KERNEL_TAB) {
            continue;
        }
        snprintf(args[0], sizeof(arg), "%llu", (unsigned long long)i);
        state.api->execute("vterminal", vterminal, vterminal_size, false, FD_INVALID, FD_INVALID, 1, args);
    }

    free(window_manager);
    free(vterminal);

    return 0;
}