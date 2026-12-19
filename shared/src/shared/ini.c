#include "ini.h"
#include "string.h"

static char* trim(char* str) {
    while (is_space(*str)) {
        str++;
    }
    char* end = str;
    while (*end != '\0') {
        end++;
    }
    while (end > str && is_space(*(end - 1))) {
        *(--end) = '\0';
    }
    return str;
}

static void strip_inline_comment(char* str) {
    bool in_quotes = false;
    char quote_char = '\0';

    for (char* p = str; *p != '\0'; p++) {
        if (!in_quotes && (*p == '"' || *p == '\'')) {
            in_quotes = true;
            quote_char = *p;
            continue;
        }
        if (in_quotes && *p == quote_char) {
            in_quotes = false;
            continue;
        }
        if (!in_quotes && (*p == ';' || *p == '#')) {
            *p = '\0';
            break;
        }
    }
}

static char* unquote(char* str) {
    char* end = str;
    while (*end != '\0') {
        end++;
    }
    if (end - str >= 2) {
        if ((str[0] == '"' && *(end - 1) == '"') || (str[0] == '\'' && *(end - 1) == '\'')) {
            *(end - 1) = '\0';
            return str + 1;
        }
    }
    return str;
}

int32_t ini_parse_string(char* buffer, ini_handler_t handler, void* user) {
    if (!buffer || !handler) {
        return -1;
    }

    if ((uint8_t)buffer[0] == 0xEF && (uint8_t)buffer[1] == 0xBB && (uint8_t)buffer[2] == 0xBF) {
        buffer += 3;
    }

    char* section = "";
    char* p = buffer;
    int32_t line_num = 0;

    while (*p != '\0') {
        line_num++;
        char* line = p;

        while (*p != '\0' && *p != '\n' && *p != '\r') {
            p++;
        }
        if (*p != '\0') {
            if (*p == '\r' && *(p + 1) == '\n') {
                *p = '\0';
                p += 2;
            }
            if (*p == '\n' || *p == '\r') {
                *p++ = '\0';
            }
        }

        line = trim(line);
        if (*line == '\0' || *line == ';' || *line == '#') {
            continue;
        }

        if (*line == '[') {
            strip_inline_comment(line);
            char* end = line + 1;
            while (*end != '\0' && *end != ']') {
                end++;
            }
            if (*end != ']') {
                return line_num;
            }
            *end = '\0';
            section = trim(line + 1);
            continue;
        }

        char* eq = line;
        while (*eq != '\0' && *eq != '=') {
            eq++;
        }
        if (*eq != '=') {
            return line_num;
        }

        *eq = '\0';
        char* key = trim(line);
        char* val = eq + 1;

        strip_inline_comment(val);
        val = unquote(trim(val));

        if (handler(user, section, key, val) == 0) {
            return -1;
        }
    }

    return 0;
}
