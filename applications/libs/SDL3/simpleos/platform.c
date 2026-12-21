#include <SDL3/SDL.h>

_Noreturn void _exit(int status)
{
    for (;;) {
    }
}

Uint64 SDL_GetPerformanceCounter(void)
{
    return 0;
}

Uint64 SDL_GetPerformanceFrequency(void)
{
    return 1000000;
}

void SDL_SYS_DelayNS(Uint64 ns)
{
}
