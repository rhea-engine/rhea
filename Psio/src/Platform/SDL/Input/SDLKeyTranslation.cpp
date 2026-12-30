/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "SDLKeyTranslation.h"

namespace psio
{
    Key TranslateSDLKeycode(SDL_Keycode key, SDL_Keymod modifiers)
    {
        // Match Win32's logical navigation keys when NumLock is off.
        // Keep the keypad identity in TranslateSDLScancode regardless.
        if ((modifiers & SDL_KMOD_NUM) == 0)
        {
            switch (key)
            {
            case SDLK_KP_0: return Key::CODE_INSERT;
            case SDLK_KP_1: return Key::CODE_END;
            case SDLK_KP_2: return Key::CODE_DOWN;
            case SDLK_KP_3: return Key::CODE_PAGEDOWN;
            case SDLK_KP_4: return Key::CODE_LEFT;
            case SDLK_KP_5: return Key::CODE_CLEAR;
            case SDLK_KP_6: return Key::CODE_RIGHT;
            case SDLK_KP_7: return Key::CODE_HOME;
            case SDLK_KP_8: return Key::CODE_UP;
            case SDLK_KP_9: return Key::CODE_PAGEUP;
            case SDLK_KP_PERIOD: return Key::CODE_DELETE;
            default: break;
            }
        }

        if (key >= SDLK_A && key <= SDLK_Z)
            return static_cast<Key>(Key::CODE_A + key - SDLK_A);

        if (key >= SDLK_1 && key <= SDLK_9)
            return static_cast<Key>(Key::CODE_1 + key - SDLK_1);

        if (key == SDLK_0)
            return Key::CODE_0;

        // SDL encodes non-printable keycodes using the scancode mask.
        // Reuse the scancode mapping only for these encoded keycodes.
        if ((key & SDLK_SCANCODE_MASK) != 0)
        {
            const auto scancode = key & ~SDLK_SCANCODE_MASK;
            if (scancode < SDL_SCANCODE_COUNT)
                return TranslateSDLScancode(static_cast<SDL_Scancode>(scancode));
            return Key::NONE;
        }

        switch (key)
        {
        case SDLK_RETURN: return Key::CODE_ENTER;
        case SDLK_ESCAPE: return Key::CODE_ESC;
        case SDLK_BACKSPACE: return Key::CODE_BACKSPACE;
        case SDLK_TAB: return Key::CODE_TAB;
        case SDLK_SPACE: return Key::CODE_SPACE;
        case SDLK_MINUS: return Key::CODE_MINUS;
        case SDLK_EQUALS: return Key::CODE_EQUALS;
        case SDLK_LEFTBRACKET: return Key::CODE_LEFTBRACKET;
        case SDLK_RIGHTBRACKET: return Key::CODE_RIGHTBRACKET;
        case SDLK_BACKSLASH: return Key::CODE_BACKSLASH;
        case SDLK_SEMICOLON: return Key::CODE_SEMICOLON;
        case SDLK_APOSTROPHE: return Key::CODE_APOSTROPHE;
        case SDLK_GRAVE: return Key::CODE_GRAVE;
        case SDLK_COMMA: return Key::CODE_COMMA;
        case SDLK_PERIOD: return Key::CODE_PERIOD;
        case SDLK_SLASH: return Key::CODE_SLASH;
        case SDLK_DELETE: return Key::CODE_DELETE;
        default: return Key::NONE;
        }
    }

    Key TranslateSDLScancode(SDL_Scancode sc)
    {
        switch (sc)
        {
        case SDL_SCANCODE_A: return Key::CODE_A;
        case SDL_SCANCODE_B: return Key::CODE_B;
        case SDL_SCANCODE_C: return Key::CODE_C;
        case SDL_SCANCODE_D: return Key::CODE_D;
        case SDL_SCANCODE_E: return Key::CODE_E;
        case SDL_SCANCODE_F: return Key::CODE_F;
        case SDL_SCANCODE_G: return Key::CODE_G;
        case SDL_SCANCODE_H: return Key::CODE_H;
        case SDL_SCANCODE_I: return Key::CODE_I;
        case SDL_SCANCODE_J: return Key::CODE_J;
        case SDL_SCANCODE_K: return Key::CODE_K;
        case SDL_SCANCODE_L: return Key::CODE_L;
        case SDL_SCANCODE_M: return Key::CODE_M;
        case SDL_SCANCODE_N: return Key::CODE_N;
        case SDL_SCANCODE_O: return Key::CODE_O;
        case SDL_SCANCODE_P: return Key::CODE_P;
        case SDL_SCANCODE_Q: return Key::CODE_Q;
        case SDL_SCANCODE_R: return Key::CODE_R;
        case SDL_SCANCODE_S: return Key::CODE_S;
        case SDL_SCANCODE_T: return Key::CODE_T;
        case SDL_SCANCODE_U: return Key::CODE_U;
        case SDL_SCANCODE_V: return Key::CODE_V;
        case SDL_SCANCODE_W: return Key::CODE_W;
        case SDL_SCANCODE_X: return Key::CODE_X;
        case SDL_SCANCODE_Y: return Key::CODE_Y;
        case SDL_SCANCODE_Z: return Key::CODE_Z;

        case SDL_SCANCODE_1: return Key::CODE_1;
        case SDL_SCANCODE_2: return Key::CODE_2;
        case SDL_SCANCODE_3: return Key::CODE_3;
        case SDL_SCANCODE_4: return Key::CODE_4;
        case SDL_SCANCODE_5: return Key::CODE_5;
        case SDL_SCANCODE_6: return Key::CODE_6;
        case SDL_SCANCODE_7: return Key::CODE_7;
        case SDL_SCANCODE_8: return Key::CODE_8;
        case SDL_SCANCODE_9: return Key::CODE_9;
        case SDL_SCANCODE_0: return Key::CODE_0;

        case SDL_SCANCODE_RETURN: return Key::CODE_ENTER;
        case SDL_SCANCODE_ESCAPE: return Key::CODE_ESC;
        case SDL_SCANCODE_BACKSPACE: return Key::CODE_BACKSPACE;
        case SDL_SCANCODE_TAB: return Key::CODE_TAB;
        case SDL_SCANCODE_SPACE: return Key::CODE_SPACE;

        case SDL_SCANCODE_MINUS: return Key::CODE_MINUS;
        case SDL_SCANCODE_EQUALS: return Key::CODE_EQUALS;
        case SDL_SCANCODE_LEFTBRACKET: return Key::CODE_LEFTBRACKET;
        case SDL_SCANCODE_RIGHTBRACKET: return Key::CODE_RIGHTBRACKET;
        case SDL_SCANCODE_BACKSLASH: return Key::CODE_BACKSLASH;
        case SDL_SCANCODE_NONUSHASH: return Key::CODE_NONUSHASH;
        case SDL_SCANCODE_SEMICOLON: return Key::CODE_SEMICOLON;
        case SDL_SCANCODE_APOSTROPHE: return Key::CODE_APOSTROPHE;
        case SDL_SCANCODE_GRAVE: return Key::CODE_GRAVE;
        case SDL_SCANCODE_COMMA: return Key::CODE_COMMA;
        case SDL_SCANCODE_PERIOD: return Key::CODE_PERIOD;
        case SDL_SCANCODE_SLASH: return Key::CODE_SLASH;
        case SDL_SCANCODE_CAPSLOCK: return Key::CODE_CAPSLOCK;

        case SDL_SCANCODE_F1: return Key::CODE_F1;
        case SDL_SCANCODE_F2: return Key::CODE_F2;
        case SDL_SCANCODE_F3: return Key::CODE_F3;
        case SDL_SCANCODE_F4: return Key::CODE_F4;
        case SDL_SCANCODE_F5: return Key::CODE_F5;
        case SDL_SCANCODE_F6: return Key::CODE_F6;
        case SDL_SCANCODE_F7: return Key::CODE_F7;
        case SDL_SCANCODE_F8: return Key::CODE_F8;
        case SDL_SCANCODE_F9: return Key::CODE_F9;
        case SDL_SCANCODE_F10: return Key::CODE_F10;
        case SDL_SCANCODE_F11: return Key::CODE_F11;
        case SDL_SCANCODE_F12: return Key::CODE_F12;

        case SDL_SCANCODE_PRINTSCREEN: return Key::CODE_PRINTSCREEN;
        case SDL_SCANCODE_SCROLLLOCK: return Key::CODE_SCROLLLOCK;
        case SDL_SCANCODE_PAUSE: return Key::CODE_PAUSE;
        case SDL_SCANCODE_INSERT: return Key::CODE_INSERT;
        case SDL_SCANCODE_HOME: return Key::CODE_HOME;
        case SDL_SCANCODE_PAGEUP: return Key::CODE_PAGEUP;
        case SDL_SCANCODE_DELETE: return Key::CODE_DELETE;
        case SDL_SCANCODE_END: return Key::CODE_END;
        case SDL_SCANCODE_PAGEDOWN: return Key::CODE_PAGEDOWN;
        case SDL_SCANCODE_RIGHT: return Key::CODE_RIGHT;
        case SDL_SCANCODE_LEFT: return Key::CODE_LEFT;
        case SDL_SCANCODE_DOWN: return Key::CODE_DOWN;
        case SDL_SCANCODE_UP: return Key::CODE_UP;

        case SDL_SCANCODE_NUMLOCKCLEAR: return Key::CODE_NUMLOCKCLEAR;
        case SDL_SCANCODE_KP_DIVIDE: return Key::CODE_KP_DIVIDE;
        case SDL_SCANCODE_KP_MULTIPLY: return Key::CODE_KP_MULTIPLY;
        case SDL_SCANCODE_KP_MINUS: return Key::CODE_KP_MINUS;
        case SDL_SCANCODE_KP_PLUS: return Key::CODE_KP_PLUS;
        case SDL_SCANCODE_KP_ENTER: return Key::CODE_KP_ENTER;
        case SDL_SCANCODE_KP_1: return Key::CODE_KP_1;
        case SDL_SCANCODE_KP_2: return Key::CODE_KP_2;
        case SDL_SCANCODE_KP_3: return Key::CODE_KP_3;
        case SDL_SCANCODE_KP_4: return Key::CODE_KP_4;
        case SDL_SCANCODE_KP_5: return Key::CODE_KP_5;
        case SDL_SCANCODE_KP_6: return Key::CODE_KP_6;
        case SDL_SCANCODE_KP_7: return Key::CODE_KP_7;
        case SDL_SCANCODE_KP_8: return Key::CODE_KP_8;
        case SDL_SCANCODE_KP_9: return Key::CODE_KP_9;
        case SDL_SCANCODE_KP_0: return Key::CODE_KP_0;
        case SDL_SCANCODE_KP_PERIOD: return Key::CODE_KP_PERIOD;

        case SDL_SCANCODE_NONUSBACKSLASH: return Key::CODE_NONUSBACKSLASH;
        case SDL_SCANCODE_APPLICATION: return Key::CODE_APPLICATION;
        case SDL_SCANCODE_KP_EQUALS: return Key::CODE_KP_EQUALS;
        case SDL_SCANCODE_F13: return Key::CODE_F13;
        case SDL_SCANCODE_F14: return Key::CODE_F14;
        case SDL_SCANCODE_F15: return Key::CODE_F15;
        case SDL_SCANCODE_F16: return Key::CODE_F16;
        case SDL_SCANCODE_F17: return Key::CODE_F17;
        case SDL_SCANCODE_F18: return Key::CODE_F18;
        case SDL_SCANCODE_F19: return Key::CODE_F19;
        case SDL_SCANCODE_F20: return Key::CODE_F20;
        case SDL_SCANCODE_F21: return Key::CODE_F21;
        case SDL_SCANCODE_F22: return Key::CODE_F22;
        case SDL_SCANCODE_F23: return Key::CODE_F23;
        case SDL_SCANCODE_F24: return Key::CODE_F24;

        case SDL_SCANCODE_EXECUTE: return Key::CODE_EXECUTE;
        case SDL_SCANCODE_HELP: return Key::CODE_HELP;
        case SDL_SCANCODE_MENU: return Key::CODE_MENU;
        case SDL_SCANCODE_SELECT: return Key::CODE_SELECT;
        case SDL_SCANCODE_STOP: return Key::CODE_STOP;
        case SDL_SCANCODE_AGAIN: return Key::CODE_AGAIN;
        case SDL_SCANCODE_UNDO: return Key::CODE_UNDO;
        case SDL_SCANCODE_CUT: return Key::CODE_CUT;
        case SDL_SCANCODE_COPY: return Key::CODE_COPY;
        case SDL_SCANCODE_PASTE: return Key::CODE_PASTE;
        case SDL_SCANCODE_FIND: return Key::CODE_FIND;
        case SDL_SCANCODE_MUTE: return Key::CODE_MUTE;
        case SDL_SCANCODE_VOLUMEUP: return Key::CODE_VOLUMEUP;
        case SDL_SCANCODE_VOLUMEDOWN: return Key::CODE_VOLUMEDOWN;

        case SDL_SCANCODE_KP_COMMA: return Key::CODE_KP_COMMA;
        case SDL_SCANCODE_KP_EQUALSAS400: return Key::CODE_KP_EQUALSAS400;
        case SDL_SCANCODE_INTERNATIONAL1: return Key::CODE_INTERNATIONAL1;
        case SDL_SCANCODE_INTERNATIONAL2: return Key::CODE_INTERNATIONAL2;
        case SDL_SCANCODE_INTERNATIONAL3: return Key::CODE_INTERNATIONAL3;
        case SDL_SCANCODE_INTERNATIONAL4: return Key::CODE_INTERNATIONAL4;
        case SDL_SCANCODE_INTERNATIONAL5: return Key::CODE_INTERNATIONAL5;
        case SDL_SCANCODE_INTERNATIONAL6: return Key::CODE_INTERNATIONAL6;
        case SDL_SCANCODE_INTERNATIONAL7: return Key::CODE_INTERNATIONAL7;
        case SDL_SCANCODE_INTERNATIONAL8: return Key::CODE_INTERNATIONAL8;
        case SDL_SCANCODE_INTERNATIONAL9: return Key::CODE_INTERNATIONAL9;
        case SDL_SCANCODE_LANG1: return Key::CODE_LANG1;
        case SDL_SCANCODE_LANG2: return Key::CODE_LANG2;
        case SDL_SCANCODE_LANG3: return Key::CODE_LANG3;
        case SDL_SCANCODE_LANG4: return Key::CODE_LANG4;
        case SDL_SCANCODE_LANG5: return Key::CODE_LANG5;
        case SDL_SCANCODE_LANG6: return Key::CODE_LANG6;
        case SDL_SCANCODE_LANG7: return Key::CODE_LANG7;
        case SDL_SCANCODE_LANG8: return Key::CODE_LANG8;
        case SDL_SCANCODE_LANG9: return Key::CODE_LANG9;

        case SDL_SCANCODE_ALTERASE: return Key::CODE_ALTERASE;
        case SDL_SCANCODE_SYSREQ: return Key::CODE_SYSREQ;
        case SDL_SCANCODE_CANCEL: return Key::CODE_CANCEL;
        case SDL_SCANCODE_CLEAR: return Key::CODE_CLEAR;
        case SDL_SCANCODE_PRIOR: return Key::CODE_PRIOR;
        case SDL_SCANCODE_RETURN2: return Key::CODE_RETURN2;
        case SDL_SCANCODE_SEPARATOR: return Key::CODE_SEPARATOR;
        case SDL_SCANCODE_OUT: return Key::CODE_OUT;
        case SDL_SCANCODE_OPER: return Key::CODE_OPER;
        case SDL_SCANCODE_CLEARAGAIN: return Key::CODE_CLEARAGAIN;
        case SDL_SCANCODE_CRSEL: return Key::CODE_CRSEL;
        case SDL_SCANCODE_EXSEL: return Key::CODE_EXSEL;

        case SDL_SCANCODE_KP_00: return Key::CODE_KP_00;
        case SDL_SCANCODE_KP_000: return Key::CODE_KP_000;
        case SDL_SCANCODE_THOUSANDSSEPARATOR: return Key::CODE_THOUSANDSSEPARATOR;
        case SDL_SCANCODE_DECIMALSEPARATOR: return Key::CODE_DECIMALSEPARATOR;
        case SDL_SCANCODE_CURRENCYUNIT: return Key::CODE_CURRENCYUNIT;
        case SDL_SCANCODE_CURRENCYSUBUNIT: return Key::CODE_CURRENCYSUBUNIT;
        case SDL_SCANCODE_KP_LEFTPAREN: return Key::CODE_KP_LEFTPAREN;
        case SDL_SCANCODE_KP_RIGHTPAREN: return Key::CODE_KP_RIGHTPAREN;
        case SDL_SCANCODE_KP_LEFTBRACE: return Key::CODE_KP_LEFTBRACE;
        case SDL_SCANCODE_KP_RIGHTBRACE: return Key::CODE_KP_RIGHTBRACE;
        case SDL_SCANCODE_KP_TAB: return Key::CODE_KP_TAB;
        case SDL_SCANCODE_KP_BACKSPACE: return Key::CODE_KP_BACKSPACE;
        case SDL_SCANCODE_KP_A: return Key::CODE_KP_A;
        case SDL_SCANCODE_KP_B: return Key::CODE_KP_B;
        case SDL_SCANCODE_KP_C: return Key::CODE_KP_C;
        case SDL_SCANCODE_KP_D: return Key::CODE_KP_D;
        case SDL_SCANCODE_KP_E: return Key::CODE_KP_E;
        case SDL_SCANCODE_KP_F: return Key::CODE_KP_F;
        case SDL_SCANCODE_KP_XOR: return Key::CODE_KP_XOR;
        case SDL_SCANCODE_KP_POWER: return Key::CODE_KP_POWER;
        case SDL_SCANCODE_KP_PERCENT: return Key::CODE_KP_PERCENT;
        case SDL_SCANCODE_KP_LESS: return Key::CODE_KP_LESS;
        case SDL_SCANCODE_KP_GREATER: return Key::CODE_KP_GREATER;
        case SDL_SCANCODE_KP_AMPERSAND: return Key::CODE_KP_AMPERSAND;
        case SDL_SCANCODE_KP_DBLAMPERSAND: return Key::CODE_KP_DBLAMPERSAND;
        case SDL_SCANCODE_KP_VERTICALBAR: return Key::CODE_KP_VERTICALBAR;
        case SDL_SCANCODE_KP_DBLVERTICALBAR: return Key::CODE_KP_DBLVERTICALBAR;
        case SDL_SCANCODE_KP_COLON: return Key::CODE_KP_COLON;
        case SDL_SCANCODE_KP_HASH: return Key::CODE_KP_HASH;
        case SDL_SCANCODE_KP_SPACE: return Key::CODE_KP_SPACE;
        case SDL_SCANCODE_KP_AT: return Key::CODE_KP_AT;
        case SDL_SCANCODE_KP_EXCLAM: return Key::CODE_KP_EXCLAM;
        case SDL_SCANCODE_KP_MEMSTORE: return Key::CODE_KP_MEMSTORE;
        case SDL_SCANCODE_KP_MEMRECALL: return Key::CODE_KP_MEMRECALL;
        case SDL_SCANCODE_KP_MEMCLEAR: return Key::CODE_KP_MEMCLEAR;
        case SDL_SCANCODE_KP_MEMADD: return Key::CODE_KP_MEMADD;
        case SDL_SCANCODE_KP_MEMSUBTRACT: return Key::CODE_KP_MEMSUBTRACT;
        case SDL_SCANCODE_KP_MEMMULTIPLY: return Key::CODE_KP_MEMMULTIPLY;
        case SDL_SCANCODE_KP_MEMDIVIDE: return Key::CODE_KP_MEMDIVIDE;
        case SDL_SCANCODE_KP_PLUSMINUS: return Key::CODE_KP_PLUSMINUS;
        case SDL_SCANCODE_KP_CLEAR: return Key::CODE_KP_CLEAR;
        case SDL_SCANCODE_KP_CLEARENTRY: return Key::CODE_KP_CLEARENTRY;
        case SDL_SCANCODE_KP_BINARY: return Key::CODE_KP_BINARY;
        case SDL_SCANCODE_KP_OCTAL: return Key::CODE_KP_OCTAL;
        case SDL_SCANCODE_KP_DECIMAL: return Key::CODE_KP_DECIMAL;
        case SDL_SCANCODE_KP_HEXADECIMAL: return Key::CODE_KP_HEXADECIMAL;

        case SDL_SCANCODE_LCTRL:
        case SDL_SCANCODE_RCTRL: return Key::CODE_CTRL;
        case SDL_SCANCODE_LSHIFT:
        case SDL_SCANCODE_RSHIFT: return Key::CODE_SHIFT;
        case SDL_SCANCODE_LALT:
        case SDL_SCANCODE_RALT: return Key::CODE_ALT;
        case SDL_SCANCODE_LGUI: return Key::CODE_LGUI;
        case SDL_SCANCODE_RGUI: return Key::CODE_RGUI;
        default: return Key::NONE;
        }
    }
}
