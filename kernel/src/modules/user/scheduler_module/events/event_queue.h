//
// Created by nikita on 23.12.2026.
//

#pragma once

#include <shared/tqueue.h>
#include "event.h"

TQUEUE_DEFINE(event_queue, event, 1 * 1024)
