//
// Created by nikita on 23.12.2026.
//

#ifndef SIMPLEOS_EVENT_QUEUE_H
#define SIMPLEOS_EVENT_QUEUE_H

#include <shared/tqueue.h>
#include "event.h"

TQUEUE_DEFINE(event_queue, event, 1 * 1024)

#endif //SIMPLEOS_EVENT_QUEUE_H
