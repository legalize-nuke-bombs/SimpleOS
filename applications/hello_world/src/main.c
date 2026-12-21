//
// Created by nikita on 16.12.2026.
//

#include <simpleos/runtime.h>


static const uint64_t TAB = 0;
static const uint32_t color_white32 = 0xFFFFFFFF;
static const uint32_t color_black32 = 0;


int main() {
    if (!simpleos_display_book_tab(TAB)) {
        return 1;
    }
    simpleos_console_set_bg_color(TAB, color_white32);
    simpleos_console_print(TAB, "Hello world\n", color_black32);
    simpleos_console_flush(TAB);
    simpleos_display_release_tab(TAB);
    return 0;
}
