//
// Created by nikita on 23.12.2026.
//

#pragma once

#include <shared/tqueue.h>
#include "event.h"
#include "modules/user/heap_module/heap_module.h"

DTQUEUE_DEFINE(event_queue, event, 1 * 1024, MALLOC, FREE)
