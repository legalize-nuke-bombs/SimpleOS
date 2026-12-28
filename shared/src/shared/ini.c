#include "ini.h"
#include "string.h"

#define INI_MAX_SECTION 512
#define INI_MAX_KEY     512
#define INI_MAX_VALUE   512

typedef struct {
    const char *begin;
    const char *end;
} slice_t;

static slice_t slice_trim(slice_t s) {
    while (s.begin < s.end && is_space(*s.begin)) {
        s.begin++;
    }
    while (s.end > s.begin && is_space(*(s.end - 1))) {
        s.end--;
    }
    return s;
}

static slice_t slice_strip_comment(slice_t s) {
    bool in_quotes = false;
    char quote = '\0';

    for (const char *p = s.begin; p < s.end; p++) {
        if (!in_quotes && (*p == '"' || *p == '\'')) {
            in_quotes = true;
            quote = *p;
        } else if (in_quotes && *p == quote) {
            in_quotes = false;
        } else if (!in_quotes && (*p == ';' || *p == '#')) {
            s.end = p;
            break;
        }
    }
    return s;
}

static slice_t slice_unquote(slice_t s) {
    if (s.end - s.begin >= 2) {
        char first = s.begin[0];
        char last = *(s.end - 1);
        if ((first == '"' && last == '"') || (first == '\'' && last == '\'')) {
            s.begin++;
            s.end--;
        }
    }
    return s;
}

static const char *slice_find(slice_t s, char ch) {
    for (const char *p = s.begin; p < s.end; p++) {
        if (*p == ch) {
            return p;
        }
    }
    return NULL;
}

static bool slice_to_cstr(slice_t s, char *out, uint64_t capacity) {
    uint64_t len = (uint64_t)(s.end - s.begin);
    if (len + 1 > capacity) {
        return false;
    }
    for (uint64_t i = 0; i < len; i++) {
        out[i] = s.begin[i];
    }
    out[len] = '\0';
    return true;
}

static slice_t next_line(const char **cursor, const char *buf_end) {
    const char *start = *cursor;
    const char *p = start;

    while (p < buf_end && *p != '\n' && *p != '\r') {
        p++;
    }

    slice_t line = { .begin = start, .end = p };

    if (p < buf_end) {
        if (*p == '\r' && (p + 1) < buf_end && *(p + 1) == '\n') {
            p += 2;
        } else {
            p += 1;
        }
    }

    *cursor = p;
    return line;
}

int32_t ini_parse_buffer(const char *buffer, uint64_t size, ini_handler_t handler, void *user) {
    if (!handler || (!buffer && size > 0)) {
        return -1;
    }
    if (size == 0) {
        return 0;
    }

    const char *cursor = buffer;
    const char *buf_end = buffer + size;

    if (size >= 3 &&
        (uint8_t)cursor[0] == 0xEF &&
        (uint8_t)cursor[1] == 0xBB &&
        (uint8_t)cursor[2] == 0xBF) {
        cursor += 3;
    }

    char section[INI_MAX_SECTION] = "";
    char key[INI_MAX_KEY];
    char val[INI_MAX_VALUE];
    int32_t line_num = 0;

    while (cursor < buf_end) {
        line_num++;
        slice_t line = next_line(&cursor, buf_end);
        if (slice_find(line, '\0')) {
            return line_num;
        }
        line = slice_trim(line);

        if (line.begin == line.end || *line.begin == ';' || *line.begin == '#') {
            continue;
        }

        if (*line.begin == '[') {
            line = slice_trim(slice_strip_comment(line));
            const char *close_bracket = slice_find(line, ']');

            if (!close_bracket || close_bracket != line.end - 1) {
                return line_num;
            }

            slice_t sec_slice = slice_trim((slice_t){ .begin = line.begin + 1, .end = close_bracket });
            if (!slice_to_cstr(sec_slice, section, sizeof(section))) {
                return line_num;
            }
            continue;
        }

        const char *eq = slice_find(line, '=');
        if (!eq) {
            return line_num;
        }

        slice_t key_slice = slice_trim((slice_t){ .begin = line.begin, .end = eq });
        slice_t val_slice = (slice_t){ .begin = eq + 1, .end = line.end };

        val_slice = slice_strip_comment(val_slice);
        val_slice = slice_unquote(slice_trim(val_slice));

        if (key_slice.begin == key_slice.end ||
            !slice_to_cstr(key_slice, key, sizeof(key)) ||
            !slice_to_cstr(val_slice, val, sizeof(val))) {
            return line_num;
        }

        if (handler(user, section, key, val) == 0) {
            return -1;
        }
    }

    return 0;
}
