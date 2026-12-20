/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef PSIO_WIN32KEYTRANSLATION_H
#define PSIO_WIN32KEYTRANSLATION_H    

#include <Psio/Input/Keyboard.h>
#include <cstdint>

namespace psio
{
    Key TranslateWin32Keycode(uint32_t keycode, bool extended = false);
    Key TranslateWin32Scancode(uint32_t scancode, bool extended);
}

#endif // !PSIO_WIN32KEYTRANSLATION_H