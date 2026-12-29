//
// Created by nikita on 27.12.2026.
//

#include <signal.h>
#include <stdlib.h>


// TODO: Implement signal delivery and handlers; currently only SIGABRT terminates the task.
void (*signal(int sig, void (*func)(int)))(int) {
    return SIG_DFL;
}
int raise(const int sig) {
    if (sig == SIGABRT) {
        _Exit(sig);
    }
    return 0;
}