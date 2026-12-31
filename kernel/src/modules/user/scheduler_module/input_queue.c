#include "input_queue.h"


void input_queue_create(input_queue *this) {
    input_event_queue_create(&this->events);
}
void input_queue_destroy(input_queue *this) {
    input_event_queue_destroy(&this->events);
}


void input_queue_push(input_queue *this, const input_event event) {
    if (input_event_queue_full(&this->events)) {
        input_event_queue_clear(&this->events);
        const input_event overflow = {.type = input_event_type_overflow};
        input_event_queue_push(&this->events, &overflow);
    }
    input_event_queue_push(&this->events, &event);
}
bool input_queue_read(input_queue *this, input_event *event) {
    return event != nullptr && input_event_queue_read(&this->events, 1, event) == 1;
}
