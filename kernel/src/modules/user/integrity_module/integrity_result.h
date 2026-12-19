//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_INTEGRITY_RESULT_H
#define SIMPLEOS_INTEGRITY_RESULT_H

#include "../../../lib/types.h"

struct integrity_result {
    bool trusted;
    const char* trusted_name;
};

#endif //SIMPLEOS_INTEGRITY_RESULT_H
