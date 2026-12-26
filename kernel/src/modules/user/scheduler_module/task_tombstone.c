#include "task_tombstone.h"


task_representation task_tombstone_get_representation(const struct task_tombstone *this) {
    return (task_representation){
        .pid = this->pid,
        .name = this->name,
        .trusted_name = this->trusted_name,
        .state = task_state_done,
        .exit_code = this->exit_code,
    };
}
