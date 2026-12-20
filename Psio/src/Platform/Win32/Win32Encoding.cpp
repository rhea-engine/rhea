/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Windows.h>
#include <limits>
#include <stdexcept>

#include "Win32Encoding.h"

namespace psio
{
    std::wstring utf8ToUtf16(std::string_view text)
    {
        if (text.empty())
            return {};

        if (text.size() > static_cast<size_t>(
            (std::numeric_limits<int>::max)()))
        {
            throw std::length_error("Text is too long");
        }

        const int inputLength = static_cast<int>(text.size());

        // Determine the required number of UTF-16 code units.
        const int length = MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS,
            text.data(), inputLength,
            nullptr, 0);

        if (length == 0)
            throw std::runtime_error("Invalid UTF-8 text");

        std::wstring result(length, L'\0');

        if (MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS,
            text.data(), inputLength,
            result.data(), length) == 0)
        {
            throw std::runtime_error("UTF-8 conversion failed");
        }

        return result;
    }

    std::string utf16ToUtf8(std::wstring_view text)
    {
        if (text.empty())
            return {};

        if (text.size() > static_cast<size_t>(
            (std::numeric_limits<int>::max)()))
        {
            throw std::length_error("Text is too long");
        }

        const int inputLength = static_cast<int>(text.size());

        // Determine the required number of UTF-8 bytes.
        const int length = WideCharToMultiByte(
            CP_UTF8, WC_ERR_INVALID_CHARS,
            text.data(), inputLength,
            nullptr, 0,
            nullptr, nullptr);

        if (length == 0)
            throw std::runtime_error("Invalid UTF-16 text");

        std::string result(length, '\0');

        if (WideCharToMultiByte(
            CP_UTF8, WC_ERR_INVALID_CHARS,
            text.data(), inputLength,
            result.data(), length,
            nullptr, nullptr) == 0)
        {
            throw std::runtime_error("UTF-16 conversion failed");
        }

        return result;
    }

    std::string Win32TextDecoder::consume(wchar_t character)
    {
        if (IS_HIGH_SURROGATE(character))
        {
            m_pending_surrogate = character;
            return {};
        }

        if (IS_LOW_SURROGATE(character))
        {
            if (!m_pending_surrogate)
                return {};

            const wchar_t pair[] = { m_pending_surrogate, character };
            reset();
            return utf16ToUtf8(std::wstring_view(pair, 2));
        }

        // An isolated high surrogate is invalid. Discard it and retain
        // the current valid character instead of emitting invalid UTF-8.
        reset();
        return utf16ToUtf8(std::wstring_view(&character, 1));
    }
}
