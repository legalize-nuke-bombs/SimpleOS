//
// Created by nikita on 06.12.2026.
//

#include "saction.h"
#include "memory.h"


void saction_create(struct saction *this) {
    memset(this, 0, sizeof(struct saction));
}
void saction_destroy(struct saction *this) {

}


void saction_invoke(struct saction *this, void *context) {
    const bool was_invoking = this->invoking;
    this->invoking = true;
    for (uint16_t i = 0; i < this->methods_count; i++) {
        const struct saction_method *const action_method = &this->methods[i];
        action_method->callback(action_method->listener, context);
    }
    this->invoking = was_invoking;
}


bool saction_try_subscribe(struct saction *this, void *listener, void (*callback)(void *listener, void *context)) {
    if (this->invoking || callback == nullptr) {
        return false;
    }
    for (uint16_t i = 0; i < this->methods_count; i++) {
        if (this->methods[i].listener == listener) {
            return false;
        }
    }
    if (this->methods_count >= SACTION_SIZE) {
        return false;
    }
    this->methods[this->methods_count] = (struct saction_method){
        .listener = listener,
        .callback = callback,
    };
    this->methods_count++;
    return true;
}
bool saction_unsubscribe(struct saction *this, void *listener) {
    if (this->invoking) {
        return false;
    }
    bool any = false;
    for (uint16_t i = 0; i < this->methods_count; i++) {
        const struct saction_method action_method = this->methods[i];
        if (action_method.listener == listener) {
            this->methods[i] = this->methods[this->methods_count - 1];
            this->methods_count--;
            i--;
            any = true;
        }
    }
    return any;
}


uint16_t saction_subscribers_count(const struct saction *this) {
    return this->methods_count;
}
bool saction_has_subscribers(const struct saction *this) {
    return this->methods_count > 0;
}
