//
// Created by nikita on 07.12.2026.
//

#ifndef SIMPLEOS_VM_DVAR_H
#define SIMPLEOS_VM_DVAR_H

#include "../../../../lib/types.h"

union vm_dvar {
    uint8_t u8;
    uint16_t u16;
    uint32_t u32;
    uint64_t u64;

    int8_t i8;
    int16_t i16;
    int32_t i32;
    int64_t i64;

    float32 f32;
    float64 f64;
};

#endif //SIMPLEOS_VM_DVAR_H
