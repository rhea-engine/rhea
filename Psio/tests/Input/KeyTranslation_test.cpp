/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <gtest/gtest.h>
#include <Psio/Input/Keyboard.h>

#ifdef PSIO_TEST_HAS_SDL
#include "../../src/Platform/SDL/Input/SDLKeyTranslation.h"
#endif

#ifdef _WIN32
#include "../../src/Platform/Win32/Input/Win32KeyTranslation.h"
#include <windows.h>
#endif

using namespace psio;

#ifdef PSIO_TEST_HAS_SDL
TEST(SDLKeyTranslation, LogicalKeys)
{
    EXPECT_EQ(TranslateSDLKeycode(SDLK_Z, SDL_KMOD_NONE), Key::CODE_Z);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_0, SDL_KMOD_NONE), Key::CODE_0);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_RETURN, SDL_KMOD_NONE), Key::CODE_ENTER);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_BACKSPACE, SDL_KMOD_NONE), Key::CODE_BACKSPACE);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_DELETE, SDL_KMOD_NONE), Key::CODE_DELETE);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_HOME, SDL_KMOD_NONE), Key::CODE_HOME);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_LEFT, SDL_KMOD_NONE), Key::CODE_LEFT);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_F13, SDL_KMOD_NONE), Key::CODE_F13);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_F24, SDL_KMOD_NONE), Key::CODE_F24);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_KP_9, SDL_KMOD_NUM), Key::CODE_KP_9);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_KP_ENTER, SDL_KMOD_NONE), Key::CODE_KP_ENTER);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_EQUALS, SDL_KMOD_NONE), Key::CODE_EQUALS);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_LCTRL, SDL_KMOD_NONE), Key::CODE_CTRL);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_RCTRL, SDL_KMOD_NONE), Key::CODE_CTRL);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_RSHIFT, SDL_KMOD_NONE), Key::CODE_SHIFT);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_RALT, SDL_KMOD_NONE), Key::CODE_ALT);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_UNKNOWN, SDL_KMOD_NONE), Key::NONE);
}

TEST(SDLKeyTranslation, NumpadNavigation)
{
    const struct {
        SDL_Keycode key;
        SDL_Scancode scancode;
        Key navigation;
        Key physical;
    } cases[] = {
        { SDLK_KP_0, SDL_SCANCODE_KP_0, Key::CODE_INSERT, Key::CODE_KP_0 },
        { SDLK_KP_1, SDL_SCANCODE_KP_1, Key::CODE_END, Key::CODE_KP_1 },
        { SDLK_KP_2, SDL_SCANCODE_KP_2, Key::CODE_DOWN, Key::CODE_KP_2 },
        { SDLK_KP_3, SDL_SCANCODE_KP_3, Key::CODE_PAGEDOWN, Key::CODE_KP_3 },
        { SDLK_KP_4, SDL_SCANCODE_KP_4, Key::CODE_LEFT, Key::CODE_KP_4 },
        { SDLK_KP_5, SDL_SCANCODE_KP_5, Key::CODE_CLEAR, Key::CODE_KP_5 },
        { SDLK_KP_6, SDL_SCANCODE_KP_6, Key::CODE_RIGHT, Key::CODE_KP_6 },
        { SDLK_KP_7, SDL_SCANCODE_KP_7, Key::CODE_HOME, Key::CODE_KP_7 },
        { SDLK_KP_8, SDL_SCANCODE_KP_8, Key::CODE_UP, Key::CODE_KP_8 },
        { SDLK_KP_9, SDL_SCANCODE_KP_9, Key::CODE_PAGEUP, Key::CODE_KP_9 },
        { SDLK_KP_PERIOD, SDL_SCANCODE_KP_PERIOD, Key::CODE_DELETE, Key::CODE_KP_PERIOD },
    };

    for (const auto& c : cases)
    {
        EXPECT_EQ(TranslateSDLKeycode(c.key, SDL_KMOD_NONE), c.navigation);
        EXPECT_EQ(TranslateSDLKeycode(c.key, SDL_KMOD_NUM), c.physical);
        EXPECT_EQ(TranslateSDLScancode(c.scancode), c.physical);
    }
    EXPECT_EQ(TranslateSDLKeycode(SDLK_KP_PLUS, SDL_KMOD_NONE), Key::CODE_KP_PLUS);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_KP_ENTER, SDL_KMOD_NUM), Key::CODE_KP_ENTER);
    EXPECT_EQ(TranslateSDLKeycode(SDLK_LEFT, SDL_KMOD_NUM), Key::CODE_LEFT);
}

TEST(SDLKeyTranslation, PhysicalKeys)
{
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_Y), Key::CODE_Y);
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_Z), Key::CODE_Z);
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_NONUSBACKSLASH), Key::CODE_NONUSBACKSLASH);
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_F24), Key::CODE_F24);
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_KP_4), Key::CODE_KP_4);
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_LEFT), Key::CODE_LEFT);
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_RCTRL), Key::CODE_CTRL);
    EXPECT_EQ(TranslateSDLScancode(SDL_SCANCODE_UNKNOWN), Key::NONE);
}
#endif

#ifdef _WIN32
TEST(Win32KeyTranslation, LogicalKeys)
{
    EXPECT_EQ(TranslateWin32Keycode('Z'), Key::CODE_Z);
    EXPECT_EQ(TranslateWin32Keycode('0'), Key::CODE_0);
    EXPECT_EQ(TranslateWin32Keycode(VK_F12), Key::CODE_F12);
    EXPECT_EQ(TranslateWin32Keycode(VK_F13), Key::CODE_F13);
    EXPECT_EQ(TranslateWin32Keycode(VK_F24), Key::CODE_F24);
    EXPECT_EQ(TranslateWin32Keycode(VK_NUMPAD0), Key::CODE_KP_0);
    EXPECT_EQ(TranslateWin32Keycode(VK_NUMPAD1), Key::CODE_KP_1);
    EXPECT_EQ(TranslateWin32Keycode(VK_NUMPAD9), Key::CODE_KP_9);
    EXPECT_EQ(TranslateWin32Keycode(VK_ADD), Key::CODE_KP_PLUS);
    EXPECT_EQ(TranslateWin32Keycode(VK_SUBTRACT), Key::CODE_KP_MINUS);
    EXPECT_EQ(TranslateWin32Keycode(VK_DIVIDE), Key::CODE_KP_DIVIDE);
    EXPECT_EQ(TranslateWin32Keycode(VK_DECIMAL), Key::CODE_KP_PERIOD);
    EXPECT_EQ(TranslateWin32Keycode(VK_RETURN, true), Key::CODE_KP_ENTER);
    EXPECT_EQ(TranslateWin32Keycode(VK_NEXT), Key::CODE_PAGEDOWN);
    EXPECT_EQ(TranslateWin32Keycode(VK_RCONTROL), Key::CODE_CTRL);
    EXPECT_EQ(TranslateWin32Keycode(VK_RSHIFT), Key::CODE_SHIFT);
    EXPECT_EQ(TranslateWin32Keycode(VK_RMENU), Key::CODE_ALT);
    EXPECT_EQ(TranslateWin32Keycode(0), Key::NONE);
}

TEST(Win32KeyTranslation, PhysicalKeys)
{
    EXPECT_EQ(TranslateWin32Scancode(0x15, false), Key::CODE_Y);
    EXPECT_EQ(TranslateWin32Scancode(0x2C, false), Key::CODE_Z);
    EXPECT_EQ(TranslateWin32Scancode(0x2D, false), Key::CODE_X);
    EXPECT_EQ(TranslateWin32Scancode(0x56, false), Key::CODE_NONUSBACKSLASH);
    EXPECT_EQ(TranslateWin32Scancode(0x1C, false), Key::CODE_ENTER);
    EXPECT_EQ(TranslateWin32Scancode(0x1C, true), Key::CODE_KP_ENTER);
    EXPECT_EQ(TranslateWin32Scancode(0x4B, false), Key::CODE_KP_4);
    EXPECT_EQ(TranslateWin32Scancode(0x4B, true), Key::CODE_LEFT);
    EXPECT_EQ(TranslateWin32Scancode(0x53, false), Key::CODE_KP_PERIOD);
    EXPECT_EQ(TranslateWin32Scancode(0x53, true), Key::CODE_DELETE);
    EXPECT_EQ(TranslateWin32Scancode(0x45, false), Key::CODE_PAUSE);
    EXPECT_EQ(TranslateWin32Scancode(0x45, true), Key::CODE_NUMLOCKCLEAR);
    EXPECT_EQ(TranslateWin32Scancode(0x37, false), Key::CODE_KP_MULTIPLY);
    EXPECT_EQ(TranslateWin32Scancode(0x37, true), Key::CODE_PRINTSCREEN);
    EXPECT_EQ(TranslateWin32Scancode(0x64, false), Key::CODE_F13);
    EXPECT_EQ(TranslateWin32Scancode(0x76, false), Key::CODE_F24);
    EXPECT_EQ(TranslateWin32Scancode(0x1D, true), Key::CODE_CTRL);
    EXPECT_EQ(TranslateWin32Scancode(0x11, true), Key::NONE);
    EXPECT_EQ(TranslateWin32Scancode(0, false), Key::NONE);
}
#endif
