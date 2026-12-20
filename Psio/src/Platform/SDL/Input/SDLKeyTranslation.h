/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef PSIO_SDLKEYTRANSLATION_H
#define PSIO_SDLKEYTRANSLATION_H    

#include <Psio/Input/Keyboard.h>

#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_keycode.h>

namespace psio
{
    Key TranslateSDLScancode(SDL_Scancode scancode);
    Key TranslateSDLKeycode(SDL_Keycode key, SDL_Keymod modifiers);
}
#endif // !PSIO_SDLKEYTRANSLATION_H
