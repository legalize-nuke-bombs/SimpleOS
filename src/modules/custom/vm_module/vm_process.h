//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_VM_PROCESS_H
#define SIMPLEOS_VM_PROCESS_H

struct vm_process;

struct vm_process* vm_process_create();
void vm_process_destroy(struct vm_process* this);



#endif //SIMPLEOS_VM_PROCESS_H
