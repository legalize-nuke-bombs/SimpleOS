//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_STACK_H
#define SIMPLEOS_VM_STACK_H

#include "../../../../lib/sstack.h"

#define VM_STACK_SIZE (16 * 1024)

SSTACK_DEFINE(vm_stack, uint8_t, VM_STACK_SIZE)

#endif //SIMPLEOS_VM_STACK_H
