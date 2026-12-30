/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef PSIO_WIN32ENCODING_H
#define PSIO_WIN32ENCODING_H

#include <string>
#include <string_view>

namespace psio
{
	std::wstring utf8ToUtf16(std::string_view text);
	std::string utf16ToUtf8(std::wstring_view text);

	// Decodes the UTF-16 code units delivered by consecutive WM_CHAR messages.
	class Win32TextDecoder
	{
	public:
		std::string consume(wchar_t character);
		void reset() { m_pending_surrogate = 0; }

	private:
		wchar_t m_pending_surrogate = 0;
	};
}

#endif // !PSIO_WIN32ENCODING_H
