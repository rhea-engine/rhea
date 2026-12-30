#include "Win32Clipboard.h"
#include <Windows.h>
#include <Winuser.h>
#include <exception>
#include <cwchar>
#include <cstring>
#include <string>
#include <string_view>
#include "../Win32Encoding.h"

namespace psio
{
    bool Win32Clipboard::setText(std::string_view text)
    {
        // 1. UTF-8 to UTF-16 conversion.
        std::wstring wideText;
        try
        {
            wideText = utf8ToUtf16(text);
        }
        catch (const std::exception&)
        {
            return false;
        }

        // 2. Allocate memory including null terminator.
        const SIZE_T bytes = (wideText.size() + 1) * sizeof(wchar_t);

        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (!memory)
            return false;

        void* destination = GlobalLock(memory);
        if (!destination)
        {
            GlobalFree(memory);
            return false;
        }

        std::memcpy(destination, wideText.c_str(), bytes);
        GlobalUnlock(memory);

        // 3. Now modify the clipboard.
        if (!OpenClipboard(nullptr))
        {
            GlobalFree(memory);
            return false;
        }

        bool success = false;

        if (EmptyClipboard())
        {
            success = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
        }

        CloseClipboard();

        // If successful, Windows has taken ownership of the memory.
        if (!success)
            GlobalFree(memory);

        return success;
    }

    bool Win32Clipboard::getText(std::string& text)
    {
        if (!OpenClipboard(nullptr))
            return false;
        HANDLE hData = GetClipboardData(CF_UNICODETEXT);
        if (!hData)
        {
            CloseClipboard();
            return false;
        }
        wchar_t* wideText = static_cast<wchar_t*>(GlobalLock(hData));
        if (!wideText)
        {
            CloseClipboard();
            return false;
        }
        // Bound the scan by the allocation and release the lock even if
        // conversion rejects malformed UTF-16.
        bool success = false;
        const auto units = GlobalSize(hData) / sizeof(wchar_t);
        const auto* end = std::wmemchr(wideText, L'\0', units);
        if (end)
        {
            try
            {
                text = utf16ToUtf8(std::wstring_view(wideText, end - wideText));
                success = true;
            }
            catch (const std::exception&)
            {
                // Invalid Unicode data is not valid clipboard text.
            }
        }
        GlobalUnlock(hData);
        CloseClipboard();
        return success;
    }
}
