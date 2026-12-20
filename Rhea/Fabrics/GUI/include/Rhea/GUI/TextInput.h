/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_GUI_TEXTINPUT
#define RHEA_GUI_TEXTINPUT

#include "Widget.h"
#include <Rhea/UnitTree.h>

namespace rhea
{
	class TextWidget;
	class Label;

	class TextInput : public Widget {
		MECLASS(TextInput, Widget)
	public:
		TextInput(std::string path_name) :
			TextInput(path_name, "//meworla/gui/textinput")
		{}
		TextInput(std::string path_name, std::string type_name) :
			Widget(path_name, type_name),
			m_label_item(nullptr),
			m_cursor_item(nullptr),
			m_textwidget(nullptr),
			m_pos(0),
			m_length(0),
			multiline(false),
			m_cursor_shown(false),
			m_cursor_timer(0.0f),
			m_has_focus(false),
			m_offset_x(0.0f)
		{
			m_commit_binding.target = nullptr;
			m_change_binding.target = nullptr;
		}

		virtual void setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values);

		// update the text
		void setText(std::string text);

		// get the current text
		std::string getText() { return m_text; }
		bool hasSelection() const { return m_selection_anchor != m_pos; }
		std::string getSelectedText() const;
		void selectAll();

		// frame handler
		void onFrame(float delta);

		// recalculate my size
		Vector2 innerSize(Vector2 size_constraints);

		// reset the textWidget
		void onSetPosition();

		// update cursor position
		void updateCursor(bool onlyCursor = false);

		bool finishEditing() override;

		// input handling
		bool onFocusGained(Event* ev, Unit* unit) override;
		bool onFocusLost(Event* ev, Unit* unit) override;
		bool onKeyPressed(Event* ev, Unit* unit) override;
		bool onTextInput(Event* ev, Unit* unit) override;
		bool onMousePressed(Event* ev, Unit* unit) override;		
		bool onMouseReleased(Event* ev, Unit* unit) override;
		bool onMouseDoubleClicked(Event* ev, Unit* unit) override;
		bool onDragStart(Event* ev, Unit* unit) override;
		bool onDragMove(Event* ev, Unit* unit) override;
		bool onDragEnd(Event* ev, Unit* unit) override;

		// events

		void ready();

		// styling
		const std::string getSelector() { return "Input"; }

		virtual bool isFocusable() const override { return true; }
		virtual bool acceptsTextInput() const override { return true; }

		void commit();

	protected:

		void updateText(bool isEvent);
		void moveCursor(size_t position, bool extend_selection);
		void replaceSelection(const std::string& text);
		void updateSelection();
		void updateScrollOffset();
		void selectWord(size_t position);

		Label* m_label_item;
		Label* m_cursor_item;
		TextWidget* m_textwidget;
		Item2D* m_selection_background = nullptr;
		size_t m_selection_anchor = 0;
		bool m_selecting = false;
		float m_double_click_timer = 1.0f;
		Vector2 m_double_click_position;
		
		// the currently entered and displayed text
		std::string m_text;
		std::string m_placeholder;

		// the text last stored in the origin (committed)		
		std::string m_committed_text;
		
		// position of cursor in text
		size_t m_pos;
		// pixel offset of cursor
		Vector2 m_cursor_position;
		
		// length of text
		size_t m_length;

		// wheter the text is multiline or not
		bool multiline;

		// cursor blink timer
		bool m_cursor_shown;
		float m_cursor_timer;

		// offset for text alignement
		float m_offset_x;

		// do we have focus
		bool m_has_focus;

		// event handling
		UnitTree::Binding m_commit_binding;
		UnitTree::Binding m_change_binding;
	};
}

#endif // !RHEA_GUI_TEXTINPUT
