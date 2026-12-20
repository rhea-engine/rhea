/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef PSIO_INPUTEVENT_H
#define PSIO_INPUTEVENT_H

#include <memory>
#include <cstdint>
#include <string>
#include <Psio/Input/Keyboard.h>

namespace psio
{
	enum class InputEventId {
		NONE,
		KEY_PRESSED,
		KEY_RELEASED,
		TEXT,
		MOUSE_MOVE,
		MOUSE_BTN_PRESSED,
		MOUSE_BTN_RELEASED,
		MOUSE_BTN_DBLCLICK,
		MOUSE_WHEEL,
		WMGR_QUIT,
		WIN_SIZE
	};

	class Window;

	class InputEvent
	{
	public:
		InputEvent(InputEventId id) :
			m_id(id),
			m_shift(false),
			m_alt(false),
			m_ctrl(false),
			m_hash(0),
			m_canceled(false)
		{}
		virtual ~InputEvent() = default;

		// factory
		static std::shared_ptr<InputEvent> createEvent(InputEventId id);

		// check if the event does match this event
		virtual bool isEvent(InputEvent* evt) { return evt->m_id == m_id; }

		// set the modifiers
		void setModifiers(bool shift, bool alt, bool ctrl);
		// get modifiers
		bool isShift() const { return m_shift; }
		bool isAlt() const { return m_alt; }
		bool isCtrl() const { return m_ctrl; }

		// get id
		InputEventId getId() const { return m_id; }

		// canceling
		bool isCanceled() const { return m_canceled; }
		void cancel() { m_canceled = true; }

		// helper for hashing the input events
		virtual void updateHash(int raw);
		unsigned long hash() { if (!m_hash) updateHash(0); return m_hash; }
		
	protected:
		InputEventId m_id;

		unsigned long m_hash;

		// canceled?
		bool m_canceled;

		// modifiers
		bool m_shift;
		bool m_alt;
		bool m_ctrl;
	};

	class KeyInputEvent : public InputEvent
	{
	public:
		KeyInputEvent(InputEventId id) :
			m_key(Key::NONE),
			m_physical_key(Key::NONE),
			InputEvent(id)
		{}

		bool isEvent(InputEvent* evt);
		void updateHash(int raw);

		void set(Key key, Key physical_key);

		Key getKey() const { return m_key; }
		Key getPhysicalKey() const { return m_physical_key; }

	protected:
		Key m_key;
		Key m_physical_key;
	};

	class TextInputEvent : public InputEvent
	{
	public:
		explicit TextInputEvent(const std::string& utf8Text) :
			InputEvent(InputEventId::TEXT), m_text(utf8Text)
		{
		}

		bool isEvent(InputEvent* evt);

		void setText(const std::string& utf8Text) { m_text = utf8Text; }
		const std::string& getText() const { return m_text; }

	private:
		std::string m_text;
	};

	class MouseInputEvent : public InputEvent
	{
	public:
		MouseInputEvent(InputEventId id) :
			m_left(false),
			m_right(false),
			m_middle(false),
			m_y(0),
			m_x(0),
			InputEvent(id)
		{}

		bool isEvent(InputEvent* evt);
		void updateHash(int raw);

		void setBtn(bool left, bool right, bool middle);
		void setPos(int x, int y);

		int getX() const { return m_x; }
		int getY() const { return m_y; }

		bool isLeft() const { return m_left; }
		bool isRight() const { return m_right; }
		bool isMiddle() const { return m_middle; }

	protected:
		bool m_left;
		bool m_right;
		bool m_middle;
		int m_x;
		int m_y;
	};

	class MouseWheelEvent : public InputEvent
	{
	public:
		MouseWheelEvent() :
			m_x(0),
			m_y(0),
			m_wheelY(0),
			m_wheelX(0),
			InputEvent(InputEventId::MOUSE_WHEEL)
		{
		}

		bool isEvent(InputEvent* evt) override;
		void updateHash(int raw) override;

		void setPos(int x, int y);
		// Wheel deltas use 120 units per notch on every platform.
		void setDelta(int wheelY, int wheelX);

		int getX() const { return m_x; }
		int getY() const { return m_y; }
		int getWheelY() const { return m_wheelY; }
		int getWheelX() const { return m_wheelX; }

	protected:
		int m_x;
		int m_y;
		int m_wheelY;  // positive = up, negative = down
		int m_wheelX;  // positive = right, negative = left
	};

	class WinSizeEvent : public InputEvent
	{
	public:
		WinSizeEvent(InputEventId id, unsigned int width, unsigned int height, Window* win) :
			m_width(width),
			m_height(height),
			m_window(win),
			InputEvent(id)
		{}
		unsigned int width() { return m_width; }
		unsigned int height() { return m_height; }
		// get the window that was resized
		Window* getWindow() { return m_window; }

	protected:
		unsigned int m_height;
		unsigned int m_width;
		Window* m_window;
	};
}

#endif // !PSIO_INPUTEVENT_H
