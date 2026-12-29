#include "task_tombstone.h"


void tasks_tombstones_create(tasks_tombstones *this) {
    this->begin = 0;
    this->count = 0;
}
void tasks_tombstones_destroy(tasks_tombstones *this) {
    tasks_tombstones_create(this);
}
void tasks_tombstones_add(tasks_tombstones *this, const task_tombstone *tombstone) {
    const uint64_t index = (this->begin + this->count) % TASK_TOMBSTONES_CAPACITY;
    this->entries[index] = *tombstone;
    if (this->count < TASK_TOMBSTONES_CAPACITY) {
        this->count++;
    }
    else {
        this->begin = (this->begin + 1) % TASK_TOMBSTONES_CAPACITY;
    }
}
const task_tombstone* tasks_tombstones_get(const tasks_tombstones *this, const uint64_t pid) {
    for (uint64_t offset = 0; offset < this->count; offset++) {
        const uint64_t index = (this->begin + offset) % TASK_TOMBSTONES_CAPACITY;
        if (this->entries[index].pid == pid) {
            return &this->entries[index];
        }
    }
    return NULL;
}
uint64_t tasks_tombstones_count(const tasks_tombstones *this) {
    return this->count;
}
tasks_tombstones_iterator tasks_tombstones_begin(const tasks_tombstones *this) {
    return (tasks_tombstones_iterator){0};
}
bool tasks_tombstones_next(const tasks_tombstones *this, tasks_tombstones_iterator *iterator, const task_tombstone **tombstone) {
    if (iterator->offset >= this->count) {
        return false;
    }
    const uint64_t index = (this->begin + iterator->offset) % TASK_TOMBSTONES_CAPACITY;
    iterator->offset++;
    *tombstone = &this->entries[index];
    return true;
}


task_representation task_tombstone_get_representation(const struct task_tombstone *this) {
    return (task_representation){
        .pid = this->pid,
        .state = task_state_finished_zombie,
        .exit_code = this->exit_code,
    };
}
