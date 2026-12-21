#include "joystick/SDL_steam_virtual_gamepad.h"

void SDL_InitSteamVirtualGamepadInfo(void)
{
}

bool SDL_SteamVirtualGamepadEnabled(void)
{
    return false;
}

bool SDL_UpdateSteamVirtualGamepadInfo(void)
{
    return false;
}

const SDL_SteamVirtualGamepadInfo *SDL_GetSteamVirtualGamepadInfo(int slot)
{
    return NULL;
}

void SDL_QuitSteamVirtualGamepadInfo(void)
{
}
