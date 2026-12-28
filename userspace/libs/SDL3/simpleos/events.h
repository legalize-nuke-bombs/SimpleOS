#pragma once

#include "window.h"
#include "events/SDL_keyboard_c.h"
#include "events/SDL_windowevents_c.h"

void SIMPLEOS_PumpEvents(SDL_VideoDevice *_this);
