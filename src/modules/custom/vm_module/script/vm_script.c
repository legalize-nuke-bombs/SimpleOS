//
// Created by nikita on 07.12.2026.
//

#include "vm_script.h"


struct vm_script_compile_output vm_script_create(const char *text) {

}
void vm_script_destroy(struct vm_script *this) {

}

vm_stack* vm_script_get_stack(struct vm_script *this) {
    return &this->stack;
}