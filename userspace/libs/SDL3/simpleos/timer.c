#include "timer.h"
#include <SDL3/SDL.h>
#include <simple_runtime.h>


Uint64 SDL_GetPerformanceCounter() {
    Uint64 ns = 0;
    if (!state.api->clock_get_ns(&ns)) {
        SDL_SetError("SimpleOS monotonic clock is unavailable");
    }
    return ns;
}
Uint64 SDL_GetPerformanceFrequency() {
    return SDL_NS_PER_SECOND;
}
void SDL_SYS_DelayNS(const Uint64 ns) {
    if (ns == 0 || state.api->sleep_ns(ns)) {
        return;
    }

    Uint64 start;
    if (!state.api->clock_get_ns(&start)) {
        SDL_SetError("SimpleOS monotonic clock is unavailable");
        return;
    }
    while (true) {
        Uint64 now;
        if (!state.api->clock_get_ns(&now)) {
            SDL_SetError("SimpleOS monotonic clock is unavailable");
            return;
        }
        if (now - start >= ns) {
            return;
        }
        SDL_CPUPauseInstruction();
    }
}
