//
// Created by nikita on 27.12.2026.
//

#include <errno.h>
#include <signal.h>
#include <stdint.h>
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
pid_t getpid() {
    if (state.pid > INT32_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    return (pid_t)state.pid;
}
pid_t waitpid(const pid_t pid, int *status, const int options) {
    if (options & ~WNOHANG) {
        errno = EINVAL;
        return -1;
    }
    if (pid == 0 || pid < -1) {
        errno = ENOSYS;
        return -1;
    }

    while (true) {
        child_exit exit;
        const child_exit_result result = pid == -1
            ? state.api->take_any_child_exit(&exit)
            : state.api->take_specific_child_exit((uint64_t)pid, &exit);
        if (result == child_exit_taken) {
            if (status) {
                *status = (int)(((uint64_t)exit.exit_code & 0xffU) << 8);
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
        if (!state.api->sleep_ns(1000000ULL)) {
            errno = EIO;
            return -1;
        }
    }
}