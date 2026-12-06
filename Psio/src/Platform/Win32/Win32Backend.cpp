/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Win32Backend.h"

#include <Psio/Input/Input.h>
#include <Psio/Window/Window.h>
#include <Psio/Timer.h>
#include <Psio/Input/Keyboard.h>
#include <Psio/IPC/IO.h>
#include <Psio/Fs/Fs.h>
#include <Psio/Window/Clipboard.h>

// KRITISCH: VOR allen Windows-Includes definieren!
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN  // Vermeidet viele veraltete APIs
#endif

// Verhindert automatisches Inkludieren von winsock.h durch windows.h
#ifndef _WINSOCKAPI_
#define _WINSOCKAPI_
#endif

// Win32 implementations
#include "Input/Win32Input.h"
#include "Window/Win32Window.h"
#include "Net/Win32Network.h"
#include "Window/Win32Clipboard.h"

namespace psio
{
    Win32Backend::Win32Backend()
    {
		m_start_ticks = Timer::getTicks();

    }

    Win32Backend::~Win32Backend() = default;

    const char* Win32Backend::GetName() const
    {
        return "Win32";
    }

    std::unique_ptr<Input> Win32Backend::CreateInput(Engine* engine)
    {
        auto input = std::make_unique<InputWin32>();
        initHwKey();

        return input;
    }

    std::unique_ptr<Window> Win32Backend::CreateNativeWindow(WindowDesc desc)
    {
        return std::make_unique<Win32Window>(desc, this);
    }

    std::unique_ptr<Network> Win32Backend::CreateNetwork(Engine* engine)
    {
        return std::make_unique<NetworkWin32>(engine);
    }

    std::unique_ptr<IO> Win32Backend::CreateIO(Engine* engine)
    {
        return std::make_unique<IO>(engine);
    }

    std::unique_ptr<Fs> Win32Backend::CreateFs(Engine* engine)
    {
        return std::make_unique<Fs>("");
    }

    std::unique_ptr<Clipboard> Win32Backend::CreateClipboard(Engine* engine)
    {
		return std::make_unique<Win32Clipboard>(engine);
    }

    void Win32Backend::SetCursor(Cursor cursor)
    {
        if (cursor == m_current_cursor)
            return;

        m_current_cursor = cursor;
        ApplyCurrentCursor();     
    }
        
    void Win32Backend::ApplyCurrentCursor()
    {
        HCURSOR hcursor = nullptr;
        switch (m_current_cursor)
        {
        case Cursor::Default:
            hcursor = ::LoadCursor(nullptr, IDC_ARROW);
            break;
        case Cursor::Pointer:
            hcursor = ::LoadCursor(nullptr, IDC_HAND);
            break;
        case Cursor::Text:
            hcursor = ::LoadCursor(nullptr, IDC_IBEAM);
            break;
        case Cursor::ResizeHorizontal:
            hcursor = ::LoadCursor(nullptr, IDC_SIZEWE);
            break;
        case Cursor::ResizeVertical:
            hcursor = ::LoadCursor(nullptr, IDC_SIZENS);
            break;
        case Cursor::ResizeDiagonal1:
            hcursor = ::LoadCursor(nullptr, IDC_SIZENWSE);
            break;
        case Cursor::ResizeDiagonal2:
            hcursor = ::LoadCursor(nullptr, IDC_SIZENESW);
            break;
        case Cursor::Move:
            hcursor = ::LoadCursor(nullptr, IDC_SIZEALL);
            break;
        case Cursor::Wait:
            hcursor = ::LoadCursor(nullptr, IDC_WAIT);
            break;
        case Cursor::Forbidden:
            hcursor = ::LoadCursor(nullptr, IDC_NO);
            break;
        }

        if (!hcursor)
            hcursor = ::LoadCursor(nullptr, IDC_ARROW);

        ::SetCursor(hcursor);
    }

    uint64_t Win32Backend::GetTicks()
    {
        return Timer::getTicks() - m_start_ticks; // or a Win32-specific implementation
    }
}