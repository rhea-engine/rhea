/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef PSIO_WIN32_BACKEND_H
#define PSIO_WIN32_BACKEND_H

#include "../../Backend/IBackend.h"

namespace psio
{
    class Win32Backend final : public IBackend
    {
    public:
        Win32Backend();
        ~Win32Backend() override;

        const char* GetName() const override;

        std::unique_ptr<Input> CreateInput(Engine* engine) override;
        std::unique_ptr<Window> CreateNativeWindow(WindowDesc desc) override;
		std::unique_ptr<Network> CreateNetwork(Engine* engine) override;
		std::unique_ptr<IO> CreateIO(Engine* engine) override;
		std::unique_ptr<Fs> CreateFs(Engine* engine) override;
		std::unique_ptr<Clipboard> CreateClipboard(Engine* engine) override;
		void SetCursor(Cursor cursor) override;
		void ApplyCurrentCursor();

        uint64_t GetTicks() override;

	private:
		uint64_t m_start_ticks;
        Cursor  m_current_cursor = Cursor::Default;
    };
}
#endif // !PSIO_WIN32_BACKEND_H
