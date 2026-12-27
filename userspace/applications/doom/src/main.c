//
// Created by nikita on 27.12.2026.
//


#include <stdio.h>
#include <stdlib.h>
#include <simple_runtime.h>
#include <string.h>
#include "doomgeneric/doomgeneric.h"
#include "doomgeneric/doomkeys.h"



static unsigned char map_key(const event_key* k) {
    switch (k->code) {
        case PIC_KEY_ESC:        return KEY_ESCAPE;
        case PIC_KEY_BACKSPACE:  return KEY_BACKSPACE;
        case PIC_KEY_TAB:        return KEY_TAB;
        case PIC_KEY_ENTER:
        case PIC_KEY_KP_ENTER:   return KEY_ENTER;
        case PIC_KEY_LCTRL:
        case PIC_KEY_RCTRL:      return KEY_FIRE;
        case PIC_KEY_LSHIFT:
        case PIC_KEY_RSHIFT:     return KEY_RSHIFT;
        case PIC_KEY_LALT:
        case PIC_KEY_RALT:       return KEY_RALT;
        case PIC_KEY_SPACE:      return KEY_USE;
        case PIC_KEY_UP:         return KEY_UPARROW;
        case PIC_KEY_DOWN:       return KEY_DOWNARROW;
        case PIC_KEY_LEFT:       return KEY_LEFTARROW;
        case PIC_KEY_RIGHT:      return KEY_RIGHTARROW;
        case PIC_KEY_EQUALS:     return KEY_EQUALS;
        case PIC_KEY_MINUS:      return KEY_MINUS;
        case PIC_KEY_F1:         return KEY_F1;
        case PIC_KEY_F2:         return KEY_F2;
        case PIC_KEY_F3:         return KEY_F3;
        case PIC_KEY_F4:         return KEY_F4;
        case PIC_KEY_F5:         return KEY_F5;
        case PIC_KEY_F6:         return KEY_F6;
        case PIC_KEY_F7:         return KEY_F7;
        case PIC_KEY_F8:         return KEY_F8;
        case PIC_KEY_F9:         return KEY_F9;
        case PIC_KEY_F10:        return KEY_F10;
        case PIC_KEY_F11:        return KEY_F11;
        case PIC_KEY_F12:        return KEY_F12;
        default:
            if (k->key >= 'A' && k->key <= 'Z') return (unsigned char)(k->key + 32);
            if (k->key >= 32 && k->key <= 126) return (unsigned char)k->key;
            return 0;
    }
}




static uint64_t tab;
static uint32_t* bb;
static bool active;
static uint64_t ns_start;


void DG_Init() {

}
void DG_DrawFrame() {
    const uint32_t dst_w = state.api->graphics_width();
    const uint32_t dst_h = state.api->graphics_height();
    const uint32_t pitch = state.api->graphics_pitch();

    const uint64_t x_step = ((uint64_t)DOOMGENERIC_RESX << 32) / dst_w;
    const uint64_t y_step = ((uint64_t)DOOMGENERIC_RESY << 32) / dst_h;
    uint64_t src_y = 0;
    for (uint32_t y = 0; y < dst_h; y++) {
        const uint32_t* src_row = DG_ScreenBuffer + (src_y >> 32) * DOOMGENERIC_RESX;
        uint32_t* dst_row = bb + y * pitch;
        uint64_t src_x = 0;

        for (uint32_t x = 0; x < dst_w; x++) {
            dst_row[x] = src_row[src_x >> 32];
            src_x += x_step;
        }
        src_y += y_step;
    }

    state.api->graphics_put_pixels(tab, bb);
}
void DG_SleepMs(const uint32_t ms) {
    const uint64_t ns = 1000000 * ms;
    uint64_t start;
    state.api->clock_get_ns(&start);
    while (true) {
        uint64_t current;
        state.api->clock_get_ns(&current);
        if (current - start >= ns) {
            break;
        }
    }
}
uint32_t DG_GetTicksMs() {
    uint64_t current;
    state.api->clock_get_ns(&current);
    return (current - ns_start) / 1000000;
}
int DG_GetKey(int* pressed, unsigned char* key) {
    event e;
    for (;;) {
        const int64_t size = state.api->file_read(FD_EVENT, sizeof(e), &e);
        if (size <= 0 || size != sizeof(e)) {
            return 0;
        }
        if (e.type == event_type_tab_switched) {
            active = e.tab_switched.new_tab_visible;
            continue;
        }
        if (e.type == event_type_key && !e.key.repeat) {
            const unsigned char dk = map_key(&e.key);
            if (dk != 0) {
                *pressed = e.key.down ? 1 : 0;
                *key = dk;
                return 1;
            }
        }
    }
}
void DG_SetWindowTitle(const char* title) {
    printf("DG_SetWindowTitle: %s\n", title);
}



int main(const int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s (tab) (wad_filename)\n", argv[0]);
        return 1;
    }

    char* end = NULL;
    tab = strtoull(argv[1], &end, 0);
    if (end == argv[1] || *end != '\0') {
        fprintf(stderr, "invalid tab: %s\n", argv[1]);
        return 1;
    }

    if (!state.api->display_book_tab(tab)) {
        fprintf(stderr, "failed to book display tab %llu", (unsigned long long)tab);
        goto done;
    }

    bb = malloc(state.api->graphics_size());
    if (bb == NULL) {
        fprintf(stderr, "failed to allocate memory for backbuffer\n");
        goto done;
    }
    state.api->clock_get_ns(&ns_start);
    state.api->display_get_current_tab(&active, NULL);

    char* doom_argv[] = { argv[0], "-iwad", argv[2], NULL };
    doomgeneric_Create(3, doom_argv);
    while (true) {
        doomgeneric_Tick();
    }

done:
    free(bb);
    state.api->display_release_tab(tab);
    return 0;
}