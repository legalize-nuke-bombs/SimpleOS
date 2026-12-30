#include <SDL3/SDL.h>
#include <simple_runtime.h>
#include "../../upstream/doomgeneric/doomgeneric.h"
#include "../../upstream/doomgeneric/i_system.h"


void DG_SleepMs(const uint32_t ms) {
    if (!state.api->sleep_ns(1000000ULL * ms)) {
        I_Error("SimpleOS scheduler sleep failed");
    }
}
uint32_t DG_GetTicksMs() {
    return (uint32_t)(SDL_GetTicksNS() / 1000000ULL);
}
