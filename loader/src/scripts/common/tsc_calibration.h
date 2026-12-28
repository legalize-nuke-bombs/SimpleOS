#pragma once

#include "core/efi_context.h"
#include <shared/types.h>

bool tsc_calibration_measure(const efi_context *efi_context, uint64_t *frequency);
