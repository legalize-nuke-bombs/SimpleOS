//
// Created by nikita on 27.12.2026.
//

#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <simple_runtime/state.h>


// TODO: Implement fork and execve.
pid_t fork() {
    errno = ENOSYS;
    return -1;
}
int execve(const char *pathname, char *const argv[], char *const envp[]) {
    errno = ENOSYS;
    return -1;
}
pid_t waitpid(const pid_t pid, int *status, int options) {
    while (true) {
        child_exit exit;
        const child_exit_result result = pid == -1
            ? state.api->take_any_child_exit(&exit)
            : state.api->take_specific_child_exit((uint64_t)pid, &exit);
        if (result == child_exit_taken) {
            if (status) {
                *status = ((int)exit.exit_code & 0xff) << 8;
            }
            return pid == -1 ? (pid_t)exit.pid : pid;
        }
        if (result == child_exit_no_child) {
            errno = ECHILD;
            return -1;
        }
        if (options & WNOHANG) {
            return 0;
        }
    }
}