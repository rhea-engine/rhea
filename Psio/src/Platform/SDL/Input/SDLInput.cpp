/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "SDLInput.h"

#include "SDLKeyTranslation.h"

#include <Psio/Input/InputEvent.h>
#include <Psio/Window/Window.h>

#include <SDL3/SDL.h>
#include <cmath>
#include <memory>
#include "../../../Input/InputEventBuilder.h"

namespace psio
{
    SDLInput::SDLInput(Engine* engine)
        : m_engine(engine)
    {
    }

    void SDLInput::update()
    {
        SDL_Event evt;
        while (SDL_PollEvent(&evt))
        {
            switch (evt.type)
            {
            case SDL_EVENT_QUIT:
            {
                addEvent(BuildQuitEvent());
                break;
            }
            case SDL_EVENT_KEY_DOWN:
            {
                addEvent(BuildKeyEvent(
                    InputEventId::KEY_PRESSED,
                    static_cast<uint32_t>(TranslateSDLScancode(evt.key.scancode)),
                    static_cast<uint32_t>(evt.key.scancode),
                    0,
                    (evt.key.mod & SDL_KMOD_SHIFT) != 0,
                    (evt.key.mod & SDL_KMOD_ALT) != 0,
                    (evt.key.mod & SDL_KMOD_CTRL) != 0));
                break;
            }
            case SDL_EVENT_KEY_UP:
            {
                addEvent(BuildKeyEvent(
                    InputEventId::KEY_RELEASED,
                    static_cast<uint32_t>(TranslateSDLScancode(evt.key.scancode)),
                    static_cast<uint32_t>(evt.key.scancode),
                    0,
                    (evt.key.mod & SDL_KMOD_SHIFT) != 0,
                    (evt.key.mod & SDL_KMOD_ALT) != 0,
                    (evt.key.mod & SDL_KMOD_CTRL) != 0));
                break;
            }
            case SDL_EVENT_TEXT_INPUT:
            {
                const char* txt = evt.text.text;
                SDL_Keymod mods = SDL_GetModState();
                addEvent(BuildTextEvent(					
                    txt ? std::string(txt) : std::string(),
                    (mods & SDL_KMOD_SHIFT) != 0,
                    (mods & SDL_KMOD_ALT) != 0,
                    (mods & SDL_KMOD_CTRL) != 0));
                break;            
            }
            case SDL_EVENT_MOUSE_MOTION:
            {
                const SDL_Keymod mods = SDL_GetModState();
                addEvent(BuildMouseEvent(
                    InputEventId::MOUSE_MOVE,
                    evt.motion.x,
                    evt.motion.y,
                    (evt.motion.state & SDL_BUTTON_LMASK) != 0,
                    (evt.motion.state & SDL_BUTTON_RMASK) != 0,
                    (evt.motion.state & SDL_BUTTON_MMASK) != 0,
                    (mods & SDL_KMOD_SHIFT) != 0,
                    (mods & SDL_KMOD_ALT) != 0,
                    (mods & SDL_KMOD_CTRL) != 0));
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            {
                const bool pressed = evt.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
                const SDL_Keymod mods = SDL_GetModState();

                const auto id = !pressed
                    ? InputEventId::MOUSE_BTN_RELEASED
                    : evt.button.clicks == 2
                    ? InputEventId::MOUSE_BTN_DBLCLICK
                    : InputEventId::MOUSE_BTN_PRESSED;

                addEvent(BuildMouseEvent(
                    id,
                    evt.button.x,
                    evt.button.y,
                    evt.button.button == SDL_BUTTON_LEFT,
                    evt.button.button == SDL_BUTTON_RIGHT,
                    evt.button.button == SDL_BUTTON_MIDDLE,
                    (mods & SDL_KMOD_SHIFT) != 0,
                    (mods & SDL_KMOD_ALT) != 0,
                    (mods & SDL_KMOD_CTRL) != 0));
                break;
            }
            case SDL_EVENT_MOUSE_WHEEL:
            {
                SDL_Keymod mods = SDL_GetModState();
                // MouseWheelEvent uses 120 units per notch, matching Win32.
                constexpr float wheel_units_per_notch = 120.0f;
                addEvent(BuildMouseWheelEvent(
                    InputEventId::MOUSE_WHEEL,
                    static_cast<int>(std::lround(evt.wheel.y * wheel_units_per_notch)),
                    static_cast<int>(std::lround(evt.wheel.x * wheel_units_per_notch)),
                    evt.wheel.mouse_x,               // mouse position X
                    evt.wheel.mouse_y,               // moouse position Y
                    (mods & SDL_KMOD_SHIFT) != 0,
                    (mods & SDL_KMOD_ALT) != 0,
                    (mods & SDL_KMOD_CTRL) != 0));
                break;
            }
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            {
                SDL_Window* sdlWindow = SDL_GetWindowFromID(evt.window.windowID);
                if (!sdlWindow)
                    break;

                SDL_PropertiesID props = SDL_GetWindowProperties(sdlWindow);
                if (!props)
                    break;

                auto* win = static_cast<psio::Window*>(
                    SDL_GetPointerProperty(props, "psio.window", nullptr));

                if (!win)
                    break;

                int pixelW = 0;
                int pixelH = 0;
                if (!SDL_GetWindowSizeInPixels(sdlWindow, &pixelW, &pixelH))
                    break;

                addEvent(std::make_shared<WinSizeEvent>(
                    InputEventId::WIN_SIZE,
                    pixelW,
                    pixelH,
                    win));

                break;
            }
            default:
                break;
            }
        }
    }
}
