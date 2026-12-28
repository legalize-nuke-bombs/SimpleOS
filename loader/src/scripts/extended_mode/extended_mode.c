//
// Created by nikita on 20.12.2026.
//

#include "extended_mode.h"
#include "modules/keyboard.h"
#include "modules/printer.h"
#include "scripts/extended_mode/console/console.h"


#define EXTENDED_MODE_ATTEMPTS_NUM 16
#define EXTENDED_MODE_WAIT_MS 1


bool extended_mode_try_enter() {
    for (uint64_t i = 0; i < EXTENDED_MODE_ATTEMPTS_NUM; i++) {
        EFI_INPUT_KEY key;
        const EFI_STATUS status = keyboard_wait_for_key_timeout(EXTENDED_MODE_WAIT_MS, &key);
        if (!EFI_ERROR(status) && (key.UnicodeChar == u's' || key.UnicodeChar == u'S')) {
            extended_mode_execute(true);
            return true;
        }
        if (status != EFI_SUCCESS && status != EFI_TIMEOUT) {
            return false;
        }
    }
    return false;
}
void extended_mode_execute(const bool show_welcome) {
    if (show_welcome) {
        printer_printf("SimpleOS recovery console\n");
        printer_printf("Type help for available commands.\n");
    }
    printer_flush();
    console_execute();
}
