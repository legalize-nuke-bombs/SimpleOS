//
// Created by nikita on 06.12.2026.
//

#include "engine.h"
#include "engine_context.h"
#include "version.h"


static struct engine {
    struct engine_context *context;
} engine;


void engine_create(struct engine_context *context) {
    engine.context = context;
}
void engine_destroy() {

}

void engine_run() {
    EFI_SYSTEM_TABLE *system_table = engine.context->system_table;

    SIMPLE_TEXT_OUTPUT_INTERFACE *out = system_table->ConOut;
    out->ClearScreen(out);
    out->OutputString(out, u"SimpleOS booted on AMD64 UEFI.\r\n");
    out->OutputString(out, VERSION_STR16);
    out->OutputString(out, u"\r\n");
    out->OutputString(out, u"Press any key to return to the firmware.\r\n");

    UINTN event_index;
    EFI_INPUT_KEY key;
    system_table->BootServices->WaitForEvent(
        1,
        &system_table->ConIn->WaitForKey,
        &event_index
    );
    system_table->ConIn->ReadKeyStroke(system_table->ConIn, &key);
}