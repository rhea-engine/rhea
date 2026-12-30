/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Win32KeyTranslation.h"

#include <windows.h>

namespace psio
{
	Key TranslateWin32Keycode(uint32_t keycode, bool extended)
	{
		if (keycode >= 'A' && keycode <= 'Z')
			return static_cast<Key>(Key::CODE_A + keycode - 'A');

		if (keycode >= '1' && keycode <= '9')
			return static_cast<Key>(Key::CODE_1 + keycode - '1');

		if (keycode == '0')
			return Key::CODE_0;

		if (keycode >= VK_F1 && keycode <= VK_F12)
			return static_cast<Key>(Key::CODE_F1 + keycode - VK_F1);

		if (keycode >= VK_F13 && keycode <= VK_F24)
			return static_cast<Key>(Key::CODE_F13 + keycode - VK_F13);

		if (keycode == VK_NUMPAD0)
			return Key::CODE_KP_0;

		if (keycode >= VK_NUMPAD1 && keycode <= VK_NUMPAD9)
			return static_cast<Key>(Key::CODE_KP_1 + keycode - VK_NUMPAD1);

		switch (keycode)
		{
		case VK_RETURN:  return extended ? Key::CODE_KP_ENTER : Key::CODE_ENTER;
		case VK_ESCAPE:  return Key::CODE_ESC;
		case VK_BACK:    return Key::CODE_BACKSPACE;
		case VK_TAB:     return Key::CODE_TAB;
		case VK_SPACE:   return Key::CODE_SPACE;

		case VK_LEFT:    return Key::CODE_LEFT;
		case VK_RIGHT:   return Key::CODE_RIGHT;
		case VK_UP:      return Key::CODE_UP;
		case VK_DOWN:    return Key::CODE_DOWN;

		case VK_HOME:    return Key::CODE_HOME;
		case VK_END:     return Key::CODE_END;
		case VK_PRIOR:   return Key::CODE_PAGEUP;
		case VK_NEXT:    return Key::CODE_PAGEDOWN;
		case VK_INSERT:  return Key::CODE_INSERT;
		case VK_DELETE:  return Key::CODE_DELETE;

		case VK_CONTROL: return Key::CODE_CTRL;
		case VK_SHIFT:   return Key::CODE_SHIFT;
		case VK_MENU:    return Key::CODE_ALT;

		case VK_LCONTROL: return Key::CODE_CTRL;
		case VK_RCONTROL: return Key::CODE_CTRL;
		case VK_LSHIFT:   return Key::CODE_SHIFT;
		case VK_RSHIFT:   return Key::CODE_SHIFT;
		case VK_LMENU:    return Key::CODE_ALT;
		case VK_RMENU:    return Key::CODE_ALT;

		case VK_CAPITAL: return Key::CODE_CAPSLOCK;
		case VK_PAUSE:   return Key::CODE_PAUSE;
		case VK_CANCEL:  return Key::CODE_CANCEL;
		case VK_SCROLL:  return Key::CODE_SCROLLLOCK;
		case VK_NUMLOCK: return Key::CODE_NUMLOCKCLEAR;
		case VK_CLEAR:   return Key::CODE_CLEAR;
		case VK_VOLUME_MUTE: return Key::CODE_MUTE;
		case VK_VOLUME_UP: return Key::CODE_VOLUMEUP;
		case VK_VOLUME_DOWN: return Key::CODE_VOLUMEDOWN;
		case VK_CRSEL:   return Key::CODE_CRSEL;
		case VK_EXSEL:   return Key::CODE_EXSEL;
		case VK_OEM_CLEAR: return Key::CODE_CLEAR;
		case VK_SELECT:  return Key::CODE_SELECT;
		case VK_PRINT:   return Key::CODE_PRINTSCREEN;
		case VK_EXECUTE: return Key::CODE_EXECUTE;
		case VK_SNAPSHOT: return Key::CODE_PRINTSCREEN;
		case VK_HELP:    return Key::CODE_HELP;
		case VK_LWIN:    return Key::CODE_LGUI;
		case VK_RWIN:    return Key::CODE_RGUI;
		case VK_APPS:    return Key::CODE_APPLICATION;

		case VK_MULTIPLY: return Key::CODE_KP_MULTIPLY;
		case VK_ADD:      return Key::CODE_KP_PLUS;
		case VK_SEPARATOR: return Key::CODE_SEPARATOR;
		case VK_SUBTRACT: return Key::CODE_KP_MINUS;
		case VK_DECIMAL:  return Key::CODE_KP_PERIOD;
		case VK_DIVIDE:   return Key::CODE_KP_DIVIDE;

		// OEM virtual keys depend on the active keyboard layout. Map
		// the unshifted symbol rather than assuming a US layout.
		case VK_OEM_1:
		case VK_OEM_PLUS:
		case VK_OEM_COMMA:
		case VK_OEM_MINUS:
		case VK_OEM_PERIOD:
		case VK_OEM_2:
		case VK_OEM_3:
		case VK_OEM_4:
		case VK_OEM_5:
		case VK_OEM_6:
		case VK_OEM_7:
		case VK_OEM_8:
		case VK_OEM_102:
			switch (MapVirtualKeyW(keycode, MAPVK_VK_TO_CHAR))
			{
			case '-': return Key::CODE_MINUS;
			case '=': return Key::CODE_EQUALS;
			case '[': return Key::CODE_LEFTBRACKET;
			case ']': return Key::CODE_RIGHTBRACKET;
			case '\\': return Key::CODE_BACKSLASH;
			case ';': return Key::CODE_SEMICOLON;
			case '\'': return Key::CODE_APOSTROPHE;
			case '`': return Key::CODE_GRAVE;
			case ',': return Key::CODE_COMMA;
			case '.': return Key::CODE_PERIOD;
			case '/': return Key::CODE_SLASH;
			default: return Key::NONE;
			}

		default:
			return Key::NONE;
		}
	}

	// Win32 keyboard messages carry an 8-bit Set 1 scan code and
	// an extended-key flag (E0). Do not resolve through a virtual key:
	// the physical position must be independent of keyboard layout.
	Key TranslateWin32Scancode(uint32_t scancode, bool extended)
	{
		if (extended)
		{
			switch (scancode)
			{
			case 0x1C: return Key::CODE_KP_ENTER;
			case 0x1D: return Key::CODE_CTRL;
			case 0x20: return Key::CODE_MUTE;
			case 0x2E: return Key::CODE_VOLUMEDOWN;
			case 0x30: return Key::CODE_VOLUMEUP;
			case 0x35: return Key::CODE_KP_DIVIDE;
			case 0x37: return Key::CODE_PRINTSCREEN;
			case 0x38: return Key::CODE_ALT;
			case 0x45: return Key::CODE_NUMLOCKCLEAR;
			case 0x46: return Key::CODE_PAUSE;
			case 0x47: return Key::CODE_HOME;
			case 0x48: return Key::CODE_UP;
			case 0x49: return Key::CODE_PAGEUP;
			case 0x4B: return Key::CODE_LEFT;
			case 0x4D: return Key::CODE_RIGHT;
			case 0x4F: return Key::CODE_END;
			case 0x50: return Key::CODE_DOWN;
			case 0x51: return Key::CODE_PAGEDOWN;
			case 0x52: return Key::CODE_INSERT;
			case 0x53: return Key::CODE_DELETE;
			case 0x5B: return Key::CODE_LGUI;
			case 0x5C: return Key::CODE_RGUI;
			case 0x5D: return Key::CODE_APPLICATION;
			default: return Key::NONE;
			}
		}

		switch (scancode)
		{
		case 0x01: return Key::CODE_ESC;
		case 0x02: return Key::CODE_1;
		case 0x03: return Key::CODE_2;
		case 0x04: return Key::CODE_3;
		case 0x05: return Key::CODE_4;
		case 0x06: return Key::CODE_5;
		case 0x07: return Key::CODE_6;
		case 0x08: return Key::CODE_7;
		case 0x09: return Key::CODE_8;
		case 0x0A: return Key::CODE_9;
		case 0x0B: return Key::CODE_0;
		case 0x0C: return Key::CODE_MINUS;
		case 0x0D: return Key::CODE_EQUALS;
		case 0x0E: return Key::CODE_BACKSPACE;
		case 0x0F: return Key::CODE_TAB;
		case 0x10: return Key::CODE_Q;
		case 0x11: return Key::CODE_W;
		case 0x12: return Key::CODE_E;
		case 0x13: return Key::CODE_R;
		case 0x14: return Key::CODE_T;
		case 0x15: return Key::CODE_Y;
		case 0x16: return Key::CODE_U;
		case 0x17: return Key::CODE_I;
		case 0x18: return Key::CODE_O;
		case 0x19: return Key::CODE_P;
		case 0x1A: return Key::CODE_LEFTBRACKET;
		case 0x1B: return Key::CODE_RIGHTBRACKET;
		case 0x1C: return Key::CODE_ENTER;
		case 0x1D: return Key::CODE_CTRL;
		case 0x1E: return Key::CODE_A;
		case 0x1F: return Key::CODE_S;
		case 0x20: return Key::CODE_D;
		case 0x21: return Key::CODE_F;
		case 0x22: return Key::CODE_G;
		case 0x23: return Key::CODE_H;
		case 0x24: return Key::CODE_J;
		case 0x25: return Key::CODE_K;
		case 0x26: return Key::CODE_L;
		case 0x27: return Key::CODE_SEMICOLON;
		case 0x28: return Key::CODE_APOSTROPHE;
		case 0x29: return Key::CODE_GRAVE;
		case 0x2A: return Key::CODE_SHIFT;
		case 0x2B: return Key::CODE_BACKSLASH;
		case 0x2C: return Key::CODE_Z;
		case 0x2D: return Key::CODE_X;
		case 0x2E: return Key::CODE_C;
		case 0x2F: return Key::CODE_V;
		case 0x30: return Key::CODE_B;
		case 0x31: return Key::CODE_N;
		case 0x32: return Key::CODE_M;
		case 0x33: return Key::CODE_COMMA;
		case 0x34: return Key::CODE_PERIOD;
		case 0x35: return Key::CODE_SLASH;
		case 0x36: return Key::CODE_SHIFT;
		case 0x37: return Key::CODE_KP_MULTIPLY;
		case 0x38: return Key::CODE_ALT;
		case 0x39: return Key::CODE_SPACE;
		case 0x3A: return Key::CODE_CAPSLOCK;
		case 0x3B: return Key::CODE_F1;
		case 0x3C: return Key::CODE_F2;
		case 0x3D: return Key::CODE_F3;
		case 0x3E: return Key::CODE_F4;
		case 0x3F: return Key::CODE_F5;
		case 0x40: return Key::CODE_F6;
		case 0x41: return Key::CODE_F7;
		case 0x42: return Key::CODE_F8;
		case 0x43: return Key::CODE_F9;
		case 0x44: return Key::CODE_F10;
		case 0x45: return Key::CODE_PAUSE;
		case 0x46: return Key::CODE_SCROLLLOCK;
		case 0x47: return Key::CODE_KP_7;
		case 0x48: return Key::CODE_KP_8;
		case 0x49: return Key::CODE_KP_9;
		case 0x4A: return Key::CODE_KP_MINUS;
		case 0x4B: return Key::CODE_KP_4;
		case 0x4C: return Key::CODE_KP_5;
		case 0x4D: return Key::CODE_KP_6;
		case 0x4E: return Key::CODE_KP_PLUS;
		case 0x4F: return Key::CODE_KP_1;
		case 0x50: return Key::CODE_KP_2;
		case 0x51: return Key::CODE_KP_3;
		case 0x52: return Key::CODE_KP_0;
		case 0x53: return Key::CODE_KP_PERIOD;
		case 0x54: return Key::CODE_PRINTSCREEN;
		case 0x56: return Key::CODE_NONUSBACKSLASH;
		case 0x57: return Key::CODE_F11;
		case 0x58: return Key::CODE_F12;
		case 0x59: return Key::CODE_KP_EQUALS;
		case 0x5C: return Key::CODE_INTERNATIONAL6;
		case 0x64: return Key::CODE_F13;
		case 0x65: return Key::CODE_F14;
		case 0x66: return Key::CODE_F15;
		case 0x67: return Key::CODE_F16;
		case 0x68: return Key::CODE_F17;
		case 0x69: return Key::CODE_F18;
		case 0x6A: return Key::CODE_F19;
		case 0x6B: return Key::CODE_F20;
		case 0x6C: return Key::CODE_F21;
		case 0x6D: return Key::CODE_F22;
		case 0x6E: return Key::CODE_F23;
		case 0x70: return Key::CODE_INTERNATIONAL2;
		case 0x71: return Key::CODE_LANG2;
		case 0x72: return Key::CODE_LANG1;
		case 0x73: return Key::CODE_INTERNATIONAL1;
		case 0x76: return Key::CODE_F24;
		case 0x77: return Key::CODE_LANG4;
		case 0x78: return Key::CODE_LANG3;
		case 0x79: return Key::CODE_INTERNATIONAL4;
		case 0x7B: return Key::CODE_INTERNATIONAL5;
		case 0x7D: return Key::CODE_INTERNATIONAL3;
		case 0x7E: return Key::CODE_KP_COMMA;
		case 0xF1: return Key::CODE_LANG2;
		case 0xF2: return Key::CODE_LANG1;
		default: return Key::NONE;
		}
	}
}
