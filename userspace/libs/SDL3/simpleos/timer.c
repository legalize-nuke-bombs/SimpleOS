#include "timer.h"
#include <SDL3/SDL.h>


Uint64 SDL_GetPerformanceCounter() {
    return 0;
}
Uint64 SDL_GetPerformanceFrequency() {
    return 1000000;
}
void SDL_SYS_DelayNS(Uint64 ns) {

}
