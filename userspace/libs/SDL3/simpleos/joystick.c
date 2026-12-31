#include "joystick.h"
#include "joystick/SDL_steam_virtual_gamepad.h"


void SDL_InitSteamVirtualGamepadInfo() {
}

bool SDL_SteamVirtualGamepadEnabled() {
    return false;
}

bool SDL_UpdateSteamVirtualGamepadInfo() {
    return false;
}

const SDL_SteamVirtualGamepadInfo *SDL_GetSteamVirtualGamepadInfo(int slot) {
    return nullptr;
}

void SDL_QuitSteamVirtualGamepadInfo() {
}
