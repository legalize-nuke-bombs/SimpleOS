//
// Created by nikita on 27.12.2026.
//

#include <signal.h>
#include <stdlib.h>
#include <errno.h>


// TODO: Implement signal delivery and handlers; currently only SIGABRT terminates the task.
void (*signal(const int sig, void (*func)(int)))(int) {
    if (sig <= 0 || sig >= NSIG) {
        errno = EINVAL;
        return SIG_ERR;
    }
    errno = ENOSYS;
    return SIG_ERR;
}
int raise(const int sig) {
    if (sig <= 0 || sig >= NSIG) {
        errno = EINVAL;
        return -1;
    }
    if (sig == SIGABRT) {
        _Exit(sig);
    }
    errno = ENOSYS;
    return -1;
}
