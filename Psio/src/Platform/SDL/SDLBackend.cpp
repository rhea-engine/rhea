/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "SDLBackend.h"

#include "Input/SDLInput.h"
#include "Window/SDLWindow.h"

#include <Psio/Net/Network.h>
#include <Psio/IPC/IO.h>
#include <Psio/Fs/Fs.h>
#if defined(_WIN32)
#include "../Win32/Net/Win32Network.h"
#else
#include "../Unix/Net/UnixNetwork.h"
#endif
#include "Window/SDLClipboard.h"

#include <SDL3/SDL.h>
#include <stdexcept>
#include <utility>

namespace psio
{
    SDLBackend::SDLBackend()
    {
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
        {
            throw std::runtime_error(SDL_GetError());
        }
        m_cursor_default = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
        m_cursor_pointer = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
        m_cursor_text = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_TEXT);
        m_cursor_resize_horizontal = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_EW_RESIZE);
        m_cursor_resize_vertical = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NS_RESIZE);
        m_cursor_resize_diagonal1 = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NWSE_RESIZE);
        m_cursor_resize_diagonal2 = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NESW_RESIZE);
        m_cursor_move = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_MOVE);
        m_cursor_wait = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_WAIT);
        m_cursor_forbidden = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NOT_ALLOWED);
    }

    SDLBackend::~SDLBackend()
    {
        SDL_DestroyCursor(m_cursor_default);
        SDL_DestroyCursor(m_cursor_pointer);
        SDL_DestroyCursor(m_cursor_text);
        SDL_DestroyCursor(m_cursor_resize_horizontal);
        SDL_DestroyCursor(m_cursor_resize_vertical);
        SDL_DestroyCursor(m_cursor_resize_diagonal1);
        SDL_DestroyCursor(m_cursor_resize_diagonal2);
        SDL_DestroyCursor(m_cursor_move);
        SDL_DestroyCursor(m_cursor_wait);
        SDL_DestroyCursor(m_cursor_forbidden);
        SDL_Quit();
    }

    const char* SDLBackend::GetName() const
    {
        return "SDL";
    }

    std::unique_ptr<Input> SDLBackend::CreateInput(Engine* engine)
    {
        return std::make_unique<SDLInput>(engine);
    }

    std::unique_ptr<Window> SDLBackend::CreateNativeWindow(WindowDesc desc)
    {
        return std::make_unique<SDLWindow>(desc);
    }

    std::unique_ptr<Network> SDLBackend::CreateNetwork(Engine* engine)
    {
#if defined(_WIN32)
        return std::make_unique<NetworkWin32>(engine);
#else
        return std::make_unique<NetworkUnix>(engine);
#endif
    }

    std::unique_ptr<IO> SDLBackend::CreateIO(Engine* engine)
    {
        return std::make_unique<IO>(engine);
    }

    std::unique_ptr<Fs> SDLBackend::CreateFs(Engine* engine)
    {
        return std::make_unique<Fs>("");
    }

	std::unique_ptr<Clipboard> SDLBackend::CreateClipboard(Engine* engine)
	{
		return std::make_unique<SDLClipboard>(engine);
	}

    uint64_t SDLBackend::GetTicks()
    {
        return SDL_GetTicksNS() / 1000;
    }

    void SDLBackend::SetCursor(Cursor cursor)
    {
        SDL_Cursor* c = nullptr;

        switch (cursor)
        {
        case Cursor::Default:  c = m_cursor_default; break;
        case Cursor::Pointer:   c = m_cursor_pointer; break;
        case Cursor::Text:  c = m_cursor_text; break;
        case Cursor::ResizeHorizontal: c = m_cursor_resize_horizontal; break;
        case Cursor::ResizeVertical: c = m_cursor_resize_vertical; break;
        case Cursor::ResizeDiagonal1: c = m_cursor_resize_diagonal1; break;
        case Cursor::ResizeDiagonal2: c = m_cursor_resize_diagonal2; break;
        case Cursor::Move: c = m_cursor_move; break;
        case Cursor::Wait: c = m_cursor_wait; break;
        case Cursor::Forbidden: c = m_cursor_forbidden; break;
        }

        SDL_SetCursor(c);
    }
}