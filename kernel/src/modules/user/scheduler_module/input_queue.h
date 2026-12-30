#pragma once

#include <shared/tqueue.h>
#include <kernel/input/input_event.h>


#define INPUT_QUEUE_CAPACITY 1024

STQUEUE_DEFINE(input_event_queue, input_event, INPUT_QUEUE_CAPACITY);


typedef struct input_queue {
    input_event_queue events;
} input_queue;


void input_queue_create(input_queue *this);
void input_queue_destroy(input_queue *this);
void input_queue_push(input_queue *this, input_event event);
bool input_queue_read(input_queue *this, input_event *event);
