//
// Created by nikita on 22.12.2026.
//

#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CONFIG_PATH "A:/initd.conf"
#define MAX_ARGS 64

static bool execute_config(char *config);
static bool execute_line(char *line);
static bool read_file(const char *path, char **out_data, uint64_t *out_size);

int main() {
    char *config = nullptr;
    uint64_t config_size;
    if (!read_file(CONFIG_PATH, &config, &config_size) || memchr(config, '\0', config_size) != nullptr) {
        free(config);
        return 1;
    }

    const bool result = execute_config(config);
    free(config);
    return result ? 0 : 1;
}

static bool execute_config(char *config) {
    bool result = true;
    char *save = nullptr;
    char *line = strtok_r(config, "\n", &save);
    while (line != nullptr) {
        if (!execute_line(line)) {
            result = false;
        }
        line = strtok_r(nullptr, "\n", &save);
    }
    return result;
}

static bool execute_line(char *line) {
    char *save = nullptr;
    char *path = strtok_r(line, " \t\r", &save);
    if (path == nullptr) {
        return true;
    }

    char *user_args[MAX_ARGS];
    uint64_t user_args_num = 0;
    char *token = strtok_r(nullptr, " \t\r", &save);
    while (token != nullptr && user_args_num < MAX_ARGS) {
        user_args[user_args_num++] = token;
        token = strtok_r(nullptr, " \t\r", &save);
    }
    if (token != nullptr) {
        return false;
    }

    char *data;
    uint64_t data_size;
    if (!read_file(path, &data, &data_size)) {
        return false;
    }

    const task_execute_result result = state.api->execute(path, data, data_size, false, nullptr, user_args_num, (const char **)user_args);
    free(data);
    return result.ok;
}

static bool read_file(const char *path, char **out_data, uint64_t *out_size) {
    if (path == nullptr || out_data == nullptr) {
        return false;
    }

    FILE *f = fopen(path, "rb");
    if (f == nullptr) {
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

    char *buffer = malloc((uint64_t)size + 1);
    if (buffer == nullptr) {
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
