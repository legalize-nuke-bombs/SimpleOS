#pragma once

#include "core/efi_context.h"
#include <shared/types.h>

uint64_t tsc_measure_frequency(const efi_context *efi_context);
