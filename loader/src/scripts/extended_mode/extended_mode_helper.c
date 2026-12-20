//
// Created by nikita on 20.12.2026.
//

#include "extended_mode_helper.h"
#include <shared/types.h>
#include <efi.h>
#include "modules/keyboard.h"
#include "extended_mode.h"


#define ATTEMPTS_NUM 10
#define WAIT_MS 1


void extended_mode_helper_execute() {
    for (uint64_t i = 0; i < ATTEMPTS_NUM; i++) {
        EFI_INPUT_KEY key;
        if (keyboard_wait_for_key_timeout(WAIT_MS, &key)) {
            if (key.UnicodeChar == u's' || key.UnicodeChar == u'S') {
                return extended_mode_execute();
            }
        }
    }
}