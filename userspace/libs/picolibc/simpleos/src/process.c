//
// Created by nikita on 27.12.2026.
//

#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <simple_runtime/state.h>


// TODO: Implement fork, execve and waitpid(-1); waitpid currently handles one PID and WNOHANG.
pid_t fork() {
    errno = ENOSYS;
    return -1;
}
int execve(const char *pathname, char *const argv[], char *const envp[]) {
    errno = ENOSYS;
    return -1;
}
pid_t waitpid(const pid_t pid, int *status, int options) {
    if (pid == -1) {
        errno = ENOSYS;
        return -1;
    }
    while (true) {
        task_representation representation;
        if (!state.api->task_get_representation(pid, &representation)) {
            errno = ECHILD;
            return -1;
        }
        if (representation.state == task_state_finished_zombie) {
            if (status) *status = representation.exit_code;
            return pid;
        }
        if (representation.state == task_state_finished_destroyed) {
            if (status == NULL) {
                return pid;
            }
            errno = ENODATA;
            return -1;
        }
        if (options & WNOHANG) {
            return 0;
        }
    }
}