/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef PSIO_SDL_BACKEND_H
#define PSIO_SDL_BACKEND_H

#include "../../Backend/IBackend.h"
#include <SDL3/SDL.h>

namespace psio
{
    class SDLBackend final : public IBackend
    {
    public:
        SDLBackend();
        ~SDLBackend() override;

        const char* GetName() const override;

        std::unique_ptr<Input> CreateInput(Engine* engine) override;
        std::unique_ptr<Window> CreateNativeWindow(WindowDesc desc) override;
        std::unique_ptr<Network> CreateNetwork(Engine* engine) override;
        std::unique_ptr<IO> CreateIO(Engine* engine) override;
        std::unique_ptr<Fs> CreateFs(Engine* engine) override;
		std::unique_ptr<Clipboard> CreateClipboard(Engine* engine) override;
		void SetCursor(Cursor cursor) override;

        uint64_t GetTicks() override;
    private:
		SDL_Cursor* m_cursor_default;
		SDL_Cursor* m_cursor_pointer;
		SDL_Cursor* m_cursor_text;
		SDL_Cursor* m_cursor_resize_horizontal;
		SDL_Cursor* m_cursor_resize_vertical;
		SDL_Cursor* m_cursor_resize_diagonal1;
		SDL_Cursor* m_cursor_resize_diagonal2;
		SDL_Cursor* m_cursor_move;
		SDL_Cursor* m_cursor_wait;
		SDL_Cursor* m_cursor_forbidden;
    };
}
#endif // !PSIO_SDL_BACKEND_H