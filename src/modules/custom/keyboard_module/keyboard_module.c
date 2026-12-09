#include "keyboard_module.h"
#include "../../../lib/saction.h"


static void keyboard_module_on_create();
static void keyboard_module_on_destroy();
const struct module_vtable keyboard_module_vtable = {
    .name = "keyboard",
    .on_create = keyboard_module_on_create,
    .on_destroy = keyboard_module_on_destroy
};


struct keyboard_module {
    struct module base;
    struct saction on_key_pressed;
} keyboard_module;


static void keyboard_module_on_create() {

}

static void keyboard_module_on_destroy() {

}


struct saction* keyboard_module_get_on_key_pressed() {
    return &keyboard_module.on_key_pressed;
}
