//
// Created by nikita on 20.12.2026.
//

#include "extended_mode_helper.h"
#include <shared/types.h>
#include <efi.h>
#include "modules/keyboard.h"
#include "extended_mode.h"


#define ATTEMPTS_NUM 16
#define WAIT_MS 1


bool extended_mode_helper_execute() {
    for (uint64_t i = 0; i < ATTEMPTS_NUM; i++) {
        EFI_INPUT_KEY key;
        const EFI_STATUS status = keyboard_wait_for_key_timeout(WAIT_MS, &key);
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
